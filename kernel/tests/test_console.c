#include "../kernel/console.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define WIDTH 80U
#define HEIGHT 25U
static uint16_t test_screen[WIDTH * HEIGHT];
static char cell_char(uint32_t row, uint32_t column) {
    return (char)(test_screen[row * WIDTH + column] & 0xFFU);
}
int main(void) {
    nebula_console_use_buffer_for_test(test_screen);
    nebula_console_clear();
    nebula_console_write("NEBULA");
    assert(cell_char(0U, 0U) == 'N');
    assert(cell_char(0U, 5U) == 'A');
    nebula_console_write_char('\n');
    nebula_console_write("OK");
    assert(cell_char(1U, 0U) == 'O');
    assert(cell_char(1U, 1U) == 'K');
    nebula_console_write_char('\b');
    assert(cell_char(1U, 1U) == ' ');
    nebula_console_write_char('\t');
    nebula_console_write_char('Q');
    assert(cell_char(1U, 4U) == 'Q');
    nebula_console_clear();
    for (uint32_t row = 0U; row < HEIGHT; ++row) {
        nebula_console_write_char((char)('A' + row));
        for (uint32_t column = 1U; column < WIDTH; ++column)
            nebula_console_write_char('x');
    }
    assert(cell_char(0U, 0U) == 'B');
    assert(cell_char(HEIGHT - 1U, 0U) == ' ');
    assert(cell_char(HEIGHT - 1U, 0U) == 'Z');
    puts("VGA text console unit tests passed.");
    return 0;
}
