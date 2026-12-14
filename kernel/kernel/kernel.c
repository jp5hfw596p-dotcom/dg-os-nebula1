#include <stdint.h>

#define COM1 0x3F8U
#define IDENTITY_MAP_LIMIT (1ULL << 30)
#define MB2_BOOT_MAGIC 0x36D76289U
#define MB2_TAG_END 0U
#define MB2_TAG_MMAP 6U
#define MB2_MIN_MMAP_ENTRY_SIZE 24U

typedef struct __attribute__((packed)) {
    uint32_t total_size;
    uint32_t reserved;
} mb2_info_header_t;

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t size;
} mb2_tag_t;

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t size;
    uint32_t entry_size;
    uint32_t entry_version;
} mb2_mmap_tag_t;

typedef struct __attribute__((packed)) {
    uint64_t base_addr;
    uint64_t length;
    uint32_t type;
    uint32_t reserved;
} mb2_mmap_entry_t;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_init(void) {
    outb(COM1 + 1U, 0x00U);
    outb(COM1 + 3U, 0x80U);
    outb(COM1 + 0U, 0x03U);
    outb(COM1 + 1U, 0x00U);
    outb(COM1 + 3U, 0x03U);
    outb(COM1 + 2U, 0xC7U);
    outb(COM1 + 4U, 0x0BU);
}

static void serial_putc(char c) {
    while ((inb(COM1 + 5U) & 0x20U) == 0U) {
        __asm__ volatile ("pause");
    }
    outb(COM1, (uint8_t)c);
}

static void serial_write(const char *text) {
    while (*text != '\0') {
        if (*text == '\n') serial_putc('\r');
        serial_putc(*text++);
    }
}

static void serial_write_u64(uint64_t value) {
    char digits[21];
    uint32_t count = 0U;

    if (value == 0U) {
        serial_putc('0');
        return;
    }

    while (value != 0U && count < (uint32_t)sizeof(digits)) {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    }

    while (count != 0U) serial_putc(digits[--count]);
}

__attribute__((noreturn))
static void halt_forever(void) {
    for (;;) __asm__ volatile ("cli; hlt");
}

/*
 * Validate the Multiboot2 memory-map tag before using any entries.
 * The current bootstrap maps only the first GiB, so reject boot-info
 * buffers outside that explicitly mapped physical range.
 */
static int validate_memory_map(uint32_t boot_info_addr) {
    if (boot_info_addr == 0U || (boot_info_addr & 7U) != 0U) return 0;
    if ((uint64_t)boot_info_addr >= IDENTITY_MAP_LIMIT) return 0;

    const mb2_info_header_t *info =
        (const mb2_info_header_t *)(uintptr_t)boot_info_addr;
    uint32_t total_size = info->total_size;

    if (total_size < 16U) return 0;
    if ((uint64_t)boot_info_addr + total_size > IDENTITY_MAP_LIMIT) return 0;

    const uint8_t *base = (const uint8_t *)info;
    uint32_t offset = 8U;
    uint32_t usable_entries = 0U;
    uint64_t usable_bytes = 0U;
    int found_end = 0;
    int found_mmap = 0;

    while (offset <= total_size - 8U) {
        const mb2_tag_t *tag = (const mb2_tag_t *)(const void *)(base + offset);

        if (tag->size < 8U || tag->size > total_size - offset) return 0;

        if (tag->type == MB2_TAG_END) {
            if (tag->size != 8U) return 0;
            found_end = 1;
            break;
        }

        if (tag->type == MB2_TAG_MMAP) {
            if (found_mmap || tag->size < 16U) return 0;

            const mb2_mmap_tag_t *mmap =
                (const mb2_mmap_tag_t *)(const void *)tag;
            if (mmap->entry_size < MB2_MIN_MMAP_ENTRY_SIZE) return 0;

            uint32_t entries_bytes = tag->size - 16U;
            if ((entries_bytes % mmap->entry_size) != 0U) return 0;

            uint32_t entry_count = entries_bytes / mmap->entry_size;
            const uint8_t *entry_ptr = (const uint8_t *)tag + 16U;

            for (uint32_t i = 0U; i < entry_count; ++i) {
                const mb2_mmap_entry_t *entry =
                    (const mb2_mmap_entry_t *)(const void *)
                    (entry_ptr + ((uint64_t)i * mmap->entry_size));

                if (entry->length == 0U) continue;
                if (entry->base_addr + entry->length < entry->base_addr) return 0;

                if (entry->type == 1U) {
                    if (UINT64_MAX - usable_bytes < entry->length) return 0;
                    usable_bytes += entry->length;
                    ++usable_entries;
                }
            }

            found_mmap = 1;
        }

        uint32_t next_offset = (offset + tag->size + 7U) & ~7U;
        if (next_offset <= offset || next_offset > total_size) return 0;
        offset = next_offset;
    }

    if (!found_end || !found_mmap || usable_entries == 0U || usable_bytes == 0U)
        return 0;

    serial_write("Memory map: ");
    serial_write_u64(usable_entries);
    serial_write(" usable entries, ");
    serial_write_u64(usable_bytes);
    serial_write(" bytes usable\n");
    return 1;
}

__attribute__((noreturn))
void kernel_main(uint32_t boot_magic, uint32_t boot_info) {
    serial_init();
    serial_write("\nDG OS NEBULA - ORIGINAL KERNEL\n");
    serial_write("NEBULA Kernel v0.2 | x86_64 long mode\n");

    if (boot_magic != MB2_BOOT_MAGIC) {
        serial_write("ERROR: invalid Multiboot2 boot signature\n");
        halt_forever();
    }

    serial_write("Boot protocol: Multiboot2 OK\n");
    serial_write("CPU mode: 64-bit long mode OK\n");
    serial_write("Paging: initial 1 GiB identity map OK\n");

    if (!validate_memory_map(boot_info)) {
        serial_write("ERROR: Multiboot2 memory map validation failed\n");
        halt_forever();
    }

    serial_write("Memory map validation: OK\n");
    serial_write("Serial diagnostics: OK\n");
    serial_write("NEBULA_MEMORY_MAP_OK\n");
    serial_write("NEBULA_KERNEL_OK\n");

    halt_forever();
}
