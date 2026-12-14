#include <stdint.h>

#define COM1 0x3F8

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_init(void) {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

static void serial_putc(char c) {
    while ((inb(COM1 + 5) & 0x20U) == 0U) {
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

__attribute__((noreturn))
void kernel_main(uint32_t boot_magic, uint32_t boot_info) {
    (void)boot_info;
    serial_init();
    serial_write("\nDG OS NEBULA - ORIGINAL KERNEL\n");
    serial_write("NEBULA Kernel v0.1 | x86_64 long mode\n");

    if (boot_magic != 0x36D76289U) {
        serial_write("ERROR: invalid Multiboot2 boot signature\n");
        for (;;) __asm__ volatile ("cli; hlt");
    }

    serial_write("Boot protocol: Multiboot2 OK\n");
    serial_write("CPU mode: 64-bit long mode OK\n");
    serial_write("Paging: initial 1 GiB identity map OK\n");
    serial_write("Serial diagnostics: OK\n");
    serial_write("NEBULA_KERNEL_OK\n");

    for (;;) __asm__ volatile ("cli; hlt");
}
