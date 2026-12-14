#include "../kernel/interrupts.h"

#include <assert.h>
#include <stdio.h>

static void expect_char(char expected) {
    const char actual = nebula_keyboard_read_char();
    assert(actual == expected);
}

int main(void) {
    nebula_keyboard_decoder_init();

    nebula_keyboard_process_scancode(0x1EU); /* a */
    expect_char('a');

    nebula_keyboard_process_scancode(0x2AU); /* left shift down */
    nebula_keyboard_process_scancode(0x1EU);
    expect_char('A');
    nebula_keyboard_process_scancode(0xAAU); /* left shift up */

    nebula_keyboard_process_scancode(0x3AU); /* caps lock */
    nebula_keyboard_process_scancode(0x1EU);
    expect_char('A');
    nebula_keyboard_process_scancode(0x2AU);
    nebula_keyboard_process_scancode(0x1EU);
    expect_char('a');
    nebula_keyboard_process_scancode(0xAAU);

    nebula_keyboard_process_scancode(0x02U); /* 1 */
    expect_char('1');
    nebula_keyboard_process_scancode(0x2AU);
    nebula_keyboard_process_scancode(0x02U);
    expect_char('!');
    nebula_keyboard_process_scancode(0xAAU);

    nebula_keyboard_process_scancode(0x9EU); /* release: ignored */
    assert(nebula_keyboard_read_char() == '\0');

    puts("Keyboard scan-code decoder unit tests passed.");
    return 0;
}
