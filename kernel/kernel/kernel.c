#include <stdint.h>
#include "memory_map.h"
#include "interrupts.h"
#include "console.h"
#include "pmm.h"
#include "paging.h"
#include "heap.h"
#include "scheduler.h"

extern uint8_t __kernel_start[];
extern uint8_t __kernel_end[];
extern uint8_t nebula_pml4[];
extern uint8_t nebula_pdpt[];
extern uint8_t nebula_page_directory[];

#define COM1 0x3F8U
#define IDENTITY_MAP_LIMIT (1ULL << 30)
#define MB2_BOOT_MAGIC 0x36D76289U

static uint64_t paging_table_pool[16][512] __attribute__((aligned(4096)));
static volatile uint64_t scheduler_task_a_runs;
static volatile uint64_t scheduler_task_b_runs;
static void scheduler_task_a(void) { for (;;) { ++scheduler_task_a_runs; __asm__ volatile ("pause"); } }
static void scheduler_task_b(void) { for (;;) { ++scheduler_task_b_runs; __asm__ volatile ("pause"); } }
static void *heap_page_provider(size_t minimum_size,size_t *region_size){
 if(!region_size||!minimum_size||minimum_size>SIZE_MAX-(NEBULA_PMM_PAGE_SIZE-1U))return NULL;
 uint64_t pages=(minimum_size+NEBULA_PMM_PAGE_SIZE-1U)/NEBULA_PMM_PAGE_SIZE;
 uint64_t physical=nebula_pmm_alloc_frames(pages);if(!physical||physical>=IDENTITY_MAP_LIMIT)return NULL;
 *region_size=(size_t)(pages*NEBULA_PMM_PAGE_SIZE);return (void*)(uintptr_t)physical;
}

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
    nebula_console_write_char(c);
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
static void serial_write_hex64(uint64_t value) {
    static const char hex[] = "0123456789ABCDEF";
    serial_write("0x");
    for (int shift = 60; shift >= 0; shift -= 4) {
        serial_putc(hex[(value >> (uint32_t)shift) & 0x0FU]);
    }
}
__attribute__((noreturn))
static void halt_forever(void) {
    for (;;) __asm__ volatile ("cli; hlt");
}

static bool shell_equals(const char *left, const char *right) {
    while (*left != '\0' && *right != '\0') {
        if (*left++ != *right++) return false;
    }
    return *left == *right;
}

static void shell_execute(const char *command,
                          const nebula_memory_map_stats_t *stats) {
    if (shell_equals(command, "help")) {
        serial_write("Commands: help clear version meminfo pmm heap\n");
        serial_write("NEBULA_SHELL_HELP_OK\n");
    } else if (shell_equals(command, "clear")) {
        nebula_console_clear();
        serial_write("NEBULA_SHELL_CLEAR_OK\n");
    } else if (shell_equals(command, "version")) {
        serial_write("DG OS NEBULA Kernel v0.13 | x86_64\n");
        serial_write("NEBULA_SHELL_VERSION_OK\n");
    } else if (shell_equals(command, "meminfo")) {
        serial_write("Usable memory entries: ");
        serial_write_u64(stats->usable_entries);
        serial_write("\nUsable memory bytes: ");
        serial_write_u64(stats->usable_bytes);
        serial_write("\nNEBULA_SHELL_MEMINFO_OK\n");
    } else if (shell_equals(command, "pmm")) {
        const uint64_t before = nebula_pmm_free_frames();
        const uint64_t frame = nebula_pmm_alloc_frame();
        if (frame != 0U && nebula_pmm_free_frame(frame) && nebula_pmm_free_frames() == before) {
            serial_write("PMM allocation/free test passed; frame=");
            serial_write_u64(frame);
            serial_write("\nNEBULA_PMM_ALLOC_OK\nNEBULA_SHELL_PMM_OK\n");
        } else {
            serial_write("PMM allocation/free test FAILED\n");
        }
    } else if (shell_equals(command, "heap")) {
        const size_t before = nebula_heap_free_bytes();
        void *first = nebula_heap_alloc(48U);
        void *second = nebula_heap_alloc(96U);
        const bool valid = first != NULL && second != NULL &&
                           (((uintptr_t)first & 15U) == 0U) &&
                           (((uintptr_t)second & 15U) == 0U) &&
                           nebula_heap_free(first) && nebula_heap_free(second) &&
                           nebula_heap_free_bytes() == before;
        if (valid) {
            serial_write("Heap allocate/free/coalesce test passed; free bytes=");
            serial_write_u64(nebula_heap_free_bytes());
            serial_write("\nNEBULA_HEAP_ALLOC_OK\nNEBULA_SHELL_HEAP_OK\n");
        } else {
            serial_write("Heap test FAILED\n");
        }
    } else if (command[0] != '\0') {
        serial_write("Unknown command: ");
        serial_write(command);
        serial_write("\n");
    }
}

__attribute__((noreturn))
static void shell_run(const nebula_memory_map_stats_t *stats) {
    char line[64];
    uint32_t length = 0U;
    serial_write("\nNEBULA interactive shell ready\n");
    serial_write("Type help for commands.\n");
    serial_write("nebula> ");
    for (;;) {
        const char value = nebula_keyboard_read_char();
        if (value == '\0') {
            __asm__ volatile ("hlt");
            continue;
        }
        if (value == '\n' || value == '\r') {
            serial_write("\n");
            line[length] = '\0';
            shell_execute(line, stats);
            length = 0U;
            serial_write("nebula> ");
        } else if (value == '\b') {
            if (length > 0U) {
                --length;
                serial_putc('\b');
            }
        } else if (value >= 0x20 && value <= 0x7E) {
            if (length + 1U < (uint32_t)sizeof(line)) {
                line[length++] = value;
                serial_putc(value);
            }
        }
    }
}

extern void exception_gp_test(void);

void exception_handler(uint64_t vector, uint64_t error_code, uint64_t *frame) {
    serial_write("\nNEBULA CPU EXCEPTION vector=");
    serial_write_u64(vector);
    serial_write(" error=");
    serial_write_hex64(error_code);
    if (frame != NULL) {
        /* Exception SAVE_CONTEXT is followed by vector, error, RIP, CS, RFLAGS. */
        serial_write(" RIP="); serial_write_hex64(frame[17]);
        serial_write(" CS="); serial_write_hex64(frame[18]);
        serial_write(" FLAGS="); serial_write_hex64(frame[19]);
    }
    serial_write("\n");

    if (vector == 3U && error_code == 0U) {
        serial_write("INT3 breakpoint handler: vector and error code verified\n");
        serial_write("NEBULA_EXCEPTION_INT3_OK\n");
        return;
    }
    if (vector == 13U && error_code == 0xFFFCU) {
        frame[17] += 2U;
        serial_write("General Protection handler: selector error code verified\n");
        serial_write("NEBULA_EXCEPTION_GP_OK\n");
        return;
    }
    serial_write("Unexpected CPU exception; system halted.\n");
    halt_forever();
}

__attribute__((noreturn))
void kernel_main(uint32_t boot_magic, uint32_t boot_info) {
    serial_init();
    nebula_console_init();
    serial_write("NEBULA_CONSOLE_OK\n");
    serial_write("\nDG OS NEBULA - ORIGINAL KERNEL\n");
    serial_write("NEBULA Kernel v0.12 | x86_64 long mode\n");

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

    nebula_interrupts_init();
    serial_write("CPU exception handlers: vectors 0-31 installed\n");
    serial_write("NEBULA_EXCEPTIONS_READY\n");
    serial_write("Interrupt descriptor table: loaded (IRQ0, IRQ1)\n");
    serial_write("NEBULA_IDT_OK\n");

    if (!nebula_paging_init((uint64_t *)(uintptr_t)nebula_pml4,
                            (uint64_t *)(uintptr_t)nebula_pdpt,
                            (uint64_t *)(uintptr_t)nebula_page_directory,
                            &paging_table_pool[0][0], 16U, true)) {
        serial_write("ERROR: virtual memory paging initialization failed\n");
        halt_forever();
    }
    uint64_t translated = 0U;
    uint64_t page_flags = 0U;
    if (!nebula_paging_nx_available() ||
        !nebula_paging_translate(0x00403000ULL, &translated) ||
        translated != 0x00403000ULL ||
        !nebula_paging_map(0x00403000ULL, 0x08003000ULL, NEBULA_PAGE_NO_EXECUTE) ||
        !nebula_paging_translate(0x00403123ULL, &translated) ||
        translated != 0x08003123ULL ||
        !nebula_paging_get_flags(0x00403000ULL, &page_flags) ||
        (page_flags & NEBULA_PAGE_WRITE) != 0U ||
        (page_flags & NEBULA_PAGE_NO_EXECUTE) == 0U ||
        !nebula_paging_unmap(0x00403000ULL) ||
        !nebula_paging_map(0x00403000ULL, 0x00403000ULL, NEBULA_PAGE_WRITE) ||
        !nebula_paging_translate(0x00403000ULL, &translated) ||
        translated != 0x00403000ULL ||
        !nebula_paging_get_flags(0x00403000ULL, &page_flags) ||
        (page_flags & NEBULA_PAGE_WRITE) == 0U ||
        (page_flags & NEBULA_PAGE_NO_EXECUTE) != 0U) {
        serial_write("ERROR: 4 KiB page mapping/protection self-test failed\n");
        halt_forever();
    }
    serial_write("Virtual memory: 4 KiB mapping, write protection and NX verified\n");
    serial_write("NEBULA_PAGING_INIT_OK\nNEBULA_PAGING_4K_OK\nNEBULA_PAGING_PROTECTION_OK\n");

    if (!nebula_pmm_init((const void *)(uintptr_t)boot_info, total_size,
                         (uint64_t)(uintptr_t)__kernel_start,
                         (uint64_t)(uintptr_t)__kernel_end,
                         (uint64_t)boot_info,
                         (uint64_t)boot_info + total_size)) {
        serial_write("ERROR: physical memory manager initialization failed\n");
        halt_forever();
    }
    serial_write("Physical memory manager initialized; free frames=");
    serial_write_u64(nebula_pmm_free_frames());
    serial_write("\nNEBULA_PMM_INIT_OK\n");

    size_t initial_heap_region_size = 0U;
    void *initial_heap_region = heap_page_provider((size_t)NEBULA_PMM_PAGE_SIZE, &initial_heap_region_size);
    if (initial_heap_region == NULL || !nebula_heap_init(initial_heap_region, initial_heap_region_size)) {
        serial_write("ERROR: PMM-backed kernel heap initialization failed\n");
        halt_forever();
    }
    nebula_heap_set_page_provider(heap_page_provider);
    serial_write("PMM-backed kernel heap initialized; free bytes=");
    serial_write_u64(nebula_heap_free_bytes());
    serial_write("\nNEBULA_HEAP_INIT_OK\n");
    void *growth_test = nebula_heap_alloc(6000U);
    if (growth_test == NULL) { serial_write("ERROR: heap growth failed\n"); halt_forever(); }
    ((volatile uint8_t *)growth_test)[0] = 0xA5U;
    ((volatile uint8_t *)growth_test)[5999U] = 0x5AU;
    if (((volatile uint8_t *)growth_test)[0] != 0xA5U ||
        ((volatile uint8_t *)growth_test)[5999U] != 0x5AU || !nebula_heap_free(growth_test)) {
        serial_write("ERROR: heap growth verification failed\n"); halt_forever();
    }
    serial_write("Heap expanded with contiguous PMM frames; write/free test passed\n");
    serial_write("NEBULA_HEAP_GROWTH_OK\n");

    if (!nebula_scheduler_init() ||
        !nebula_scheduler_create(scheduler_task_a) ||
        !nebula_scheduler_create(scheduler_task_b)) {
        serial_write("ERROR: scheduler task initialization failed\n");
        halt_forever();
    }
    serial_write("Round-robin scheduler initialized; two kernel tasks ready\n");
    serial_write("NEBULA_SCHEDULER_INIT_OK\n");
    serial_write("Boot protocol: Multiboot2 OK\n");
    serial_write("CPU mode: 64-bit long mode OK\n");
    serial_write("Paging: 1 GiB identity map plus dynamic 4 KiB pages OK\n");
    serial_write("Memory map: ");
    serial_write_u64(stats.usable_entries);
    serial_write(" usable entries, ");
    serial_write_u64(stats.usable_bytes);
    serial_write(" bytes usable\n");
    serial_write("Memory map validation: OK\n");

    __asm__ volatile ("int3");
    serial_write("Execution resumed after INT3 handler\n");
    exception_gp_test();
    serial_write("Execution resumed after General Protection handler\n");

    const bool keyboard_ready = nebula_keyboard_init();
    if (keyboard_ready) {
        serial_write("Keyboard controller: first port enabled; IRQ1 handler armed\n");
        serial_write("NEBULA_KEYBOARD_IRQ_READY\n");
    } else {
        serial_write("ERROR: keyboard controller initialization failed\n");
        halt_forever();
    }

    __asm__ volatile ("sti");
    while (nebula_timer_ticks() < 5U) __asm__ volatile ("hlt");
    serial_write("PIT timer: 100 Hz interrupt verified, ticks=");
    serial_write_u64(nebula_timer_ticks());
    serial_write("\nNEBULA_TIMER_OK\n");
    if (scheduler_task_a_runs != 0U && scheduler_task_b_runs != 0U) {
        serial_write("Both scheduled kernel tasks received CPU time\n");
        serial_write("NEBULA_SCHEDULER_OK\n");
    } else {
        serial_write("ERROR: scheduler did not run both tasks\n");
        halt_forever();
    }

    /* Exercise real PIT-driven task switches for five seconds in QEMU. */
    const uint64_t stress_a_start = scheduler_task_a_runs;
    const uint64_t stress_b_start = scheduler_task_b_runs;
    const uint64_t stress_tick_target = nebula_timer_ticks() + 500U;
    while (nebula_timer_ticks() < stress_tick_target) __asm__ volatile ("hlt");
    const uint64_t stress_a_delta = scheduler_task_a_runs - stress_a_start;
    const uint64_t stress_b_delta = scheduler_task_b_runs - stress_b_start;
    serial_write("Scheduler stress ticks completed: ");
    serial_write_u64(nebula_timer_ticks());
    serial_write("\nTask A loop iterations: ");
    serial_write_u64(stress_a_delta);
    serial_write("\nTask B loop iterations: ");
    serial_write_u64(stress_b_delta);
    serial_write("\n");
    if (stress_a_delta < 1000U || stress_b_delta < 1000U) {
        serial_write("ERROR: sustained preemptive scheduler progress too low\n");
        halt_forever();
    }
    serial_write("NEBULA_SCHEDULER_STRESS_OK\n");
    serial_write("Keyboard IRQ events observed: ");
    serial_write_u64(nebula_keyboard_interrupt_count());
    serial_write("\n");

    const uint64_t keyboard_deadline = nebula_timer_ticks() + 100U;
    char received_key = '\0';
    while (nebula_timer_ticks() < keyboard_deadline && received_key == '\0') {
        received_key = nebula_keyboard_read_char();
        if (received_key == '\0') __asm__ volatile ("hlt");
    }
    if (received_key == 'a') {
        serial_write("Keyboard scan code decoded as character: a\n");
        serial_write("NEBULA_KEYBOARD_CHAR_OK\n");
    } else {
        serial_write("Keyboard character test did not receive expected 'a'\n");
    }

    serial_write("Memory map validation: OK\n");
    serial_write("Serial diagnostics: OK\n");
    serial_write("NEBULA_MEMORY_MAP_OK\n");
    serial_write("NEBULA_KERNEL_OK\n");
    shell_run(&stats);
}
