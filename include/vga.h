#ifndef SNAKEOS_VGA_H
#define SNAKEOS_VGA_H

#include "types.h"

/*
 * SnakeOS — VGA Text Mode Driver
 * 
 * The VGA text buffer is memory-mapped at 0xB8000.
 * Each cell is 2 bytes: [ASCII char][attribute byte]
 * Attribute byte: [blink:1][bg:3][fg:4]
 * 
 * Standard 80x25 text mode (mode 3).
 */

/* VGA text buffer dimensions */
#define VGA_WIDTH   80
#define VGA_HEIGHT  25
#define VGA_BUFFER  0xB8000

/* VGA color constants */
enum vga_color {
    VGA_BLACK         = 0,
    VGA_BLUE          = 1,
    VGA_GREEN         = 2,
    VGA_CYAN          = 3,
    VGA_RED           = 4,
    VGA_MAGENTA       = 5,
    VGA_BROWN         = 6,
    VGA_LIGHT_GREY    = 7,
    VGA_DARK_GREY     = 8,
    VGA_LIGHT_BLUE    = 9,
    VGA_LIGHT_GREEN   = 10,
    VGA_LIGHT_CYAN    = 11,
    VGA_LIGHT_RED     = 12,
    VGA_LIGHT_MAGENTA = 13,
    VGA_YELLOW        = 14,
    VGA_WHITE         = 15,
};

/* Public API */
void vga_init(void);
void vga_clear(void);
void vga_putchar(char c);
void vga_print(const char *str);
void vga_set_color(uint8_t fg, uint8_t bg);
void vga_printf(const char *fmt, ...);
void vga_print_hex(uint32_t value);
void vga_print_dec(int32_t value);

#endif /* SNAKEOS_VGA_H */
