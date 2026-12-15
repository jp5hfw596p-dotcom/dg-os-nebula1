#include "interrupts.h"
#include "scheduler.h"

#define PIC1_COMMAND 0x20U
#define PIC1_DATA    0x21U
#define PIC2_COMMAND 0xA0U
#define PIC2_DATA    0xA1U
#define PIT_CHANNEL0 0x40U
#define PIT_COMMAND  0x43U
#define KBD_DATA     0x60U
#define KBD_STATUS   0x64U
#define KBD_COMMAND  0x64U
#define PIT_HZ       100U
#define PIT_INPUT_HZ 1193182U

typedef struct __attribute__((packed)) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t attributes;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t reserved;
} idt_entry_t;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} idt_pointer_t;

static idt_entry_t idt[256] __attribute__((aligned(16)));
static volatile uint64_t timer_ticks;
static volatile uint64_t keyboard_irqs;

extern void irq0_stub(void);
extern void irq1_stub(void);
extern void (*exception_stub_table[32])(void);

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void debug_serial(const char *text) {
    for (uint32_t i = 0U; text[i] != '\0'; ++i) {
        while ((inb(0x3FDU) & 0x20U) == 0U) __asm__ volatile ("pause");
        outb(0x3F8U, (uint8_t)text[i]);
    }
}


static void debug_hex64(uint64_t value) {
    static const char digits[] = "0123456789ABCDEF";
    for (int shift = 60; shift >= 0; shift -= 4) {
        while ((inb(0x3FDU) & 0x20U) == 0U) __asm__ volatile ("pause");
        outb(0x3F8U, (uint8_t)digits[(value >> (uint32_t)shift) & 0x0FU]);
    }
}

static void io_wait(void) {
    outb(0x80U, 0U);
}

static void idt_set_gate(uint8_t vector, uintptr_t handler) {
    idt_entry_t *gate = &idt[vector];
    gate->offset_low = (uint16_t)(handler & 0xFFFFU);
    gate->selector = 0x08U;
    gate->ist = 0U;
    gate->attributes = 0x8EU;
    gate->offset_middle = (uint16_t)((handler >> 16) & 0xFFFFU);
    gate->offset_high = (uint32_t)(handler >> 32);
    gate->reserved = 0U;
}

static void idt_init(void) {
    debug_serial("IDT: clear begin\n");
    for (uint32_t i = 0U; i < 256U; ++i) {
        idt[i].offset_low = 0U;
        idt[i].selector = 0U;
        idt[i].ist = 0U;
        idt[i].attributes = 0U;
        idt[i].offset_middle = 0U;
        idt[i].offset_high = 0U;
        idt[i].reserved = 0U;
    }

    debug_serial("IDT: clear complete\n");
    debug_serial("IDT: exception table loop begin\n");
    for (uint32_t i = 0U; i < 32U; ++i) {
        const uintptr_t handler = (uintptr_t)exception_stub_table[i];
        idt_set_gate((uint8_t)i, handler);
        debug_serial("IDT: vector ");
        outb(0x3F8U, (uint8_t)(i < 10U ? ('0' + i) : ('A' + i - 10U)));
        debug_serial(" installed\n");
    }
    debug_serial("IDT: exceptions complete\n");
    idt_set_gate(32U, (uintptr_t)irq0_stub);
    idt_set_gate(33U, (uintptr_t)irq1_stub);
    debug_serial("IDT: IRQ gates complete\n");

    const idt_pointer_t pointer = {
        (uint16_t)(sizeof(idt) - 1U),
        (uint64_t)(uintptr_t)idt
    };
    debug_serial("IDT: gates populated\n");
    __asm__ volatile ("lidt %0" : : "m"(pointer));
    debug_serial("IDT: lidt completed\n");
}

static void pic_remap(void) {
    outb(PIC1_COMMAND, 0x11U);
    io_wait();
    outb(PIC2_COMMAND, 0x11U);
    io_wait();
    outb(PIC1_DATA, 0x20U);
    io_wait();
    outb(PIC2_DATA, 0x28U);
    io_wait();
    outb(PIC1_DATA, 0x04U);
    io_wait();
    outb(PIC2_DATA, 0x02U);
    io_wait();
    outb(PIC1_DATA, 0x01U);
    io_wait();
    outb(PIC2_DATA, 0x01U);
    io_wait();

    /* Only timer IRQ0 and keyboard IRQ1 are enabled on the master PIC. */
    outb(PIC1_DATA, 0xFCU);
    outb(PIC2_DATA, 0xFFU);
}

static void pit_init(void) {
    const uint16_t divisor = (uint16_t)(PIT_INPUT_HZ / PIT_HZ);
    outb(PIT_COMMAND, 0x36U);
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFFU));
    outb(PIT_CHANNEL0, (uint8_t)(divisor >> 8));
}

static bool wait_input_buffer_empty(void) {
    for (uint32_t i = 0U; i < 100000U; ++i) {
        if ((inb(KBD_STATUS) & 0x02U) == 0U) return true;
        __asm__ volatile ("pause");
    }
    return false;
}

static bool wait_output_buffer_full(void) {
    for (uint32_t i = 0U; i < 100000U; ++i) {
        if ((inb(KBD_STATUS) & 0x01U) != 0U) return true;
        __asm__ volatile ("pause");
    }
    return false;
}

bool nebula_keyboard_init(void) {
    if (!wait_input_buffer_empty()) return false;
    outb(KBD_COMMAND, 0xAEU); /* Enable first PS/2 port. */
    if (!wait_input_buffer_empty()) return false;

    /* Enable scanning and require the keyboard's ACK before reporting ready. */
    for (uint32_t attempt = 0U; attempt < 2U; ++attempt) {
        if (!wait_input_buffer_empty()) return false;
        outb(KBD_DATA, 0xF4U);
        if (!wait_output_buffer_full()) return false;

        const uint8_t response = inb(KBD_DATA);
        if (response == 0xFAU) {
            nebula_keyboard_decoder_init();
            return true; /* ACK */
        }
        if (response != 0xFEU) return false; /* Only RESEND is retryable. */
    }
    return false;
}

void nebula_interrupts_init(void) {
    __asm__ volatile ("cli");
    debug_serial("IRQ: entering IDT init\n");
    idt_init();
    debug_serial("IRQ: IDT init returned\n");
    pic_remap();
    pit_init();
}

uint64_t nebula_timer_ticks(void) {
    return timer_ticks;
}

uint64_t nebula_keyboard_interrupt_count(void) {
    return keyboard_irqs;
}

uint64_t *irq0_handler(uint64_t *saved_context) {
    ++timer_ticks;
    uint64_t *next_context = nebula_scheduler_schedule(saved_context);
    if (timer_ticks <= 3U) {
        debug_serial("SCHED tick=");
        debug_hex64(timer_ticks);
        debug_serial(" saved=");
        debug_hex64((uint64_t)(uintptr_t)saved_context);
        debug_serial(" next=");
        debug_hex64((uint64_t)(uintptr_t)next_context);
        debug_serial(" RIP=");
        debug_hex64(next_context[15]);
        debug_serial(" CS=");
        debug_hex64(next_context[16]);
        debug_serial(" FLAGS=");
        debug_hex64(next_context[17]);
        debug_serial("\\n");
        for (uint32_t i = 0U; i < NEBULA_CPU_CONTEXT_WORDS; ++i) {
            debug_serial("SCHED frame[");
            debug_hex64(i);
            debug_serial("]=");
            debug_hex64(next_context[i]);
            debug_serial("\\n");
        }
    }
    outb(PIC1_COMMAND, 0x20U);
    return next_context;
}

void irq1_handler(void) {
    const uint8_t scancode = inb(KBD_DATA);
    nebula_keyboard_process_scancode(scancode);
    ++keyboard_irqs;
    outb(PIC1_COMMAND, 0x20U);
}
