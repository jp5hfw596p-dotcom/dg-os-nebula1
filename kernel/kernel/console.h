#ifndef NEBULA_CONSOLE_H
#define NEBULA_CONSOLE_H
#include <stdint.h>
void nebula_console_init(void);
void nebula_console_clear(void);
void nebula_console_write_char(char value);
void nebula_console_write(const char *text);
void nebula_console_use_buffer_for_test(volatile uint16_t *buffer);
#endif
