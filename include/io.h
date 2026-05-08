#ifndef SNAKEOS_IO_H
#define SNAKEOS_IO_H

#include "types.h"

/*
 * SnakeOS — x86 I/O Port Access
 *
 * Inline assembly wrappers for IN/OUT instructions.
 * Used by all hardware drivers (PIC, PIT, keyboard, VGA cursor, etc.)
 */

/* Write a byte to an I/O port */
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

/* Read a byte from an I/O port */
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* Write a word (16-bit) to an I/O port */
static inline void outw(uint16_t port, uint16_t val) {
    __asm__ volatile("outw %0, %1" : : "a"(val), "Nd"(port));
}

/* Read a word (16-bit) from an I/O port */
static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* Short I/O delay (~1μs) */
static inline void io_wait(void) {
    outb(0x80, 0);
}

#endif /* SNAKEOS_IO_H */
