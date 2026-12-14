#include "interrupts.h"

#define KEYBOARD_BUFFER_SIZE 64U
#define KEYBOARD_BUFFER_MASK (KEYBOARD_BUFFER_SIZE - 1U)

static volatile char input_buffer[KEYBOARD_BUFFER_SIZE];
static volatile uint8_t input_head;
static volatile uint8_t input_tail;
static bool left_shift_down;
static bool right_shift_down;
static bool caps_lock;
static bool extended_scancode;

static const char normal_map[128] = {
    [0x02]='1', [0x03]='2', [0x04]='3', [0x05]='4', [0x06]='5',
    [0x07]='6', [0x08]='7', [0x09]='8', [0x0A]='9', [0x0B]='0',
    [0x0C]='-', [0x0D]='=', [0x0E]='\b', [0x0F]='\t',
    [0x10]='q', [0x11]='w', [0x12]='e', [0x13]='r', [0x14]='t',
    [0x15]='y', [0x16]='u', [0x17]='i', [0x18]='o', [0x19]='p',
    [0x1A]='[', [0x1B]=']', [0x1C]='\n',
    [0x1E]='a', [0x1F]='s', [0x20]='d', [0x21]='f', [0x22]='g',
    [0x23]='h', [0x24]='j', [0x25]='k', [0x26]='l',
    [0x27]=';', [0x28]='\'', [0x29]='`', [0x2B]='\\',
    [0x2C]='z', [0x2D]='x', [0x2E]='c', [0x2F]='v', [0x30]='b',
    [0x31]='n', [0x32]='m', [0x33]=',', [0x34]='.', [0x35]='/',
    [0x39]=' '
};

static const char shifted_map[128] = {
    [0x02]='!', [0x03]='@', [0x04]='#', [0x05]='$', [0x06]='%',
    [0x07]='^', [0x08]='&', [0x09]='*', [0x0A]='(', [0x0B]=')',
    [0x0C]='_', [0x0D]='+', [0x1A]='{', [0x1B]='}',
    [0x27]=':', [0x28]='"', [0x29]='~', [0x2B]='|',
    [0x33]='<', [0x34]='>', [0x35]='?'
};

void nebula_keyboard_decoder_init(void) {
    input_head = 0U;
    input_tail = 0U;
    left_shift_down = false;
    right_shift_down = false;
    caps_lock = false;
    extended_scancode = false;
}

static void queue_character(char value) {
    const uint8_t next = (uint8_t)((input_head + 1U) & KEYBOARD_BUFFER_MASK);
    if (next == input_tail) return; /* Drop new input rather than corrupt the queue. */
    input_buffer[input_head] = value;
    input_head = next;
}

void nebula_keyboard_process_scancode(uint8_t scancode) {
    if (scancode == 0xE0U || scancode == 0xE1U) {
        extended_scancode = true;
        return;
    }
    if (extended_scancode) {
        extended_scancode = false;
        return; /* Extended navigation keys are not translated yet. */
    }
    if (scancode == 0x2AU) {
        left_shift_down = true;
        return;
    }
    if (scancode == 0x36U) {
        right_shift_down = true;
        return;
    }
    if (scancode == 0xAAU) {
        left_shift_down = false;
        return;
    }
    if (scancode == 0xB6U) {
        right_shift_down = false;
        return;
    }
    if (scancode == 0x3AU) {
        caps_lock = !caps_lock;
        return;
    }
    if ((scancode & 0x80U) != 0U) return;

    const bool shift_down = left_shift_down || right_shift_down;
    char value = normal_map[scancode];
    if (value >= 'a' && value <= 'z') {
        const bool uppercase = shift_down != caps_lock;
        if (uppercase) value = (char)(value - 'a' + 'A');
    } else if (shift_down && shifted_map[scancode] != '\0') {
        value = shifted_map[scancode];
    }

    if (value != '\0') queue_character(value);
}

char nebula_keyboard_read_char(void) {
    if (input_tail == input_head) return '\0';
    const char value = input_buffer[input_tail];
    input_tail = (uint8_t)((input_tail + 1U) & KEYBOARD_BUFFER_MASK);
    return value;
}
