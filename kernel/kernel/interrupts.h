#ifndef NEBULA_INTERRUPTS_H
#define NEBULA_INTERRUPTS_H

#include <stdbool.h>
#include <stdint.h>

void nebula_interrupts_init(void);
bool nebula_keyboard_init(void);
uint64_t nebula_timer_ticks(void);
uint64_t nebula_keyboard_interrupt_count(void);
void nebula_keyboard_decoder_init(void);
void nebula_keyboard_process_scancode(uint8_t scancode);
char nebula_keyboard_read_char(void);

#endif
