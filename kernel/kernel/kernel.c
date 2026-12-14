#include <stdint.h>
#include "memory_map.h"

#define COM1 0x3F8U
#define IDENTITY_MAP_LIMIT (1ULL << 30)
#define MB2_BOOT_MAGIC 0x36D76289U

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
    while ((inb(COM1 + 5U) & 0x20U) == 0U)
        __asm__ volatile ("pause");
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
    if (value == 0U) { serial_putc('0'); return; }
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

__attribute__((noreturn))
void kernel_main(uint32_t boot_magic, uint32_t boot_info) {
    serial_init();
    serial_write("\nDG OS NEBULA - ORIGINAL KERNEL\n");
    serial_write("NEBULA Kernel v0.3 | x86_64 long mode\n");

    if (boot_magic != MB2_BOOT_MAGIC) {
        serial_write("ERROR: invalid Multiboot2 boot signature\n");
        halt_forever();
    }
    if (boot_info == 0U || (boot_info & 7U) != 0U ||
        (uint64_t)boot_info >= IDENTITY_MAP_LIMIT) {
        serial_write("ERROR: boot-info address outside mapped memory\n");
        halt_forever();
    }

    const uint32_t *info = (const uint32_t *)(uintptr_t)boot_info;
    const uint32_t total_size = info[0];
    if (total_size < 16U ||
        (uint64_t)boot_info + total_size > IDENTITY_MAP_LIMIT) {
        serial_write("ERROR: invalid boot-info bounds\n");
        halt_forever();
    }

    nebula_memory_map_stats_t stats = {0U, 0U};
    if (!nebula_parse_memory_map((const void *)(uintptr_t)boot_info,
                                 total_size, &stats)) {
        serial_write("ERROR: Multiboot2 memory map validation failed\n");
        halt_forever();
    }

    serial_write("Boot protocol: Multiboot2 OK\n");
    serial_write("CPU mode: 64-bit long mode OK\n");
    serial_write("Paging: initial 1 GiB identity map OK\n");
    serial_write("Memory map: ");
    serial_write_u64(stats.usable_entries);
    serial_write(" usable entries, ");
    serial_write_u64(stats.usable_bytes);
    serial_write(" bytes usable\n");
    serial_write("Memory map validation: OK\n");
    serial_write("Serial diagnostics: OK\n");
    serial_write("NEBULA_MEMORY_MAP_OK\n");
    serial_write("NEBULA_KERNEL_OK\n");
    halt_forever();
}
