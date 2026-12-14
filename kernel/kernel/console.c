#include "console.h"
#define CONSOLE_WIDTH 80U
#define CONSOLE_HEIGHT 25U
#define CONSOLE_CELLS (CONSOLE_WIDTH * CONSOLE_HEIGHT)
#define CONSOLE_ATTRIBUTE 0x0FU
#define VGA_MEMORY ((volatile uint16_t *)0xB8000U)
static volatile uint16_t *screen = VGA_MEMORY;
static uint32_t cursor_row;
static uint32_t cursor_column;
static uint16_t make_cell(char value) {
    return (uint16_t)(((uint16_t)CONSOLE_ATTRIBUTE << 8) | (uint8_t)value);
}
static void scroll_if_needed(void) {
    if (cursor_row < CONSOLE_HEIGHT) return;
    for (uint32_t i = 0U; i < CONSOLE_CELLS - CONSOLE_WIDTH; ++i)
        screen[i] = screen[i + CONSOLE_WIDTH];
    for (uint32_t i = CONSOLE_CELLS - CONSOLE_WIDTH; i < CONSOLE_CELLS; ++i)
        screen[i] = make_cell(' ');
    cursor_row = CONSOLE_HEIGHT - 1U;
}
void nebula_console_use_buffer_for_test(volatile uint16_t *buffer) {
    screen = buffer;
    cursor_row = 0U;
    cursor_column = 0U;
}
void nebula_console_clear(void) {
    for (uint32_t i = 0U; i < CONSOLE_CELLS; ++i) screen[i] = make_cell(' ');
    cursor_row = 0U;
    cursor_column = 0U;
}
void nebula_console_init(void) {
    screen = VGA_MEMORY;
    nebula_console_clear();
}
void nebula_console_write_char(char value) {
    if (value == '\r') { cursor_column = 0U; return; }
    if (value == '\n') { cursor_column = 0U; ++cursor_row; scroll_if_needed(); return; }
    if (value == '\b') {
        if (cursor_column > 0U) {
            --cursor_column;
            screen[cursor_row * CONSOLE_WIDTH + cursor_column] = make_cell(' ');
        }
        return;
    }
    if (value == '\t') {
        const uint32_t spaces = 4U - (cursor_column % 4U);
        for (uint32_t i = 0U; i < spaces; ++i) nebula_console_write_char(' ');
        return;
    }
    screen[cursor_row * CONSOLE_WIDTH + cursor_column] = make_cell(value);
    ++cursor_column;
    if (cursor_column >= CONSOLE_WIDTH) {
        cursor_column = 0U;
        ++cursor_row;
        scroll_if_needed();
    }
}
void nebula_console_write(const char *text) {
    if (text == 0) return;
    while (*text != '\0') nebula_console_write_char(*text++);
}
