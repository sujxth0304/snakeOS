#ifndef SNAKEOS_KEYBOARD_H
#define SNAKEOS_KEYBOARD_H

#include "types.h"

/*
 * SnakeOS — PS/2 Keyboard Driver
 *
 * Handles IRQ 1 (IDT 33). Translates scancode set 1 make codes to ASCII
 * and stores them in a 64-byte ring buffer. Supports Shift for uppercase.
 */

void keyboard_init(void);
int  keyboard_haskey(void);
char keyboard_getchar(void);

#endif /* SNAKEOS_KEYBOARD_H */
