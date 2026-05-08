/*
 * SnakeOS — VGA Text Mode Driver
 * 
 * Implements 80x25 text-mode output by writing directly to the VGA
 * text buffer at physical address 0xB8000. Each cell is 2 bytes:
 * the character byte and an attribute byte (foreground + background color).
 *
 * Supports scrolling, cursor tracking, newlines, tabs, and colored output.
 */

#include "vga.h"

/* ---------- Internal state ---------- */
static uint16_t *vga_buffer = (uint16_t *)VGA_BUFFER;
static uint8_t   vga_row    = 0;
static uint8_t   vga_col    = 0;
static uint8_t   vga_attr   = 0;   /* Current attribute byte */

/* ---------- Helpers ---------- */

/* Build a VGA attribute byte from fg and bg colors */
static inline uint8_t make_attr(uint8_t fg, uint8_t bg) {
    return (bg << 4) | (fg & 0x0F);
}

/* Build a VGA entry (char + attribute) */
static inline uint16_t make_entry(char c, uint8_t attr) {
    return (uint16_t)c | ((uint16_t)attr << 8);
}

/* Scroll the screen up by one line */
static void vga_scroll(void) {
    /* Move all rows up by one */
    for (int i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH; i++) {
        vga_buffer[i] = vga_buffer[i + VGA_WIDTH];
    }
    /* Clear the last row */
    uint16_t blank = make_entry(' ', vga_attr);
    for (int i = (VGA_HEIGHT - 1) * VGA_WIDTH; i < VGA_HEIGHT * VGA_WIDTH; i++) {
        vga_buffer[i] = blank;
    }
    vga_row = VGA_HEIGHT - 1;
}

/* ---------- Public API ---------- */

/*
 * vga_init — Initialize the VGA driver with default colors and clear screen
 */
void vga_init(void) {
    vga_attr = make_attr(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_row = 0;
    vga_col = 0;
    vga_clear();
}

/*
 * vga_clear — Fill the entire screen with blank characters
 */
void vga_clear(void) {
    uint16_t blank = make_entry(' ', vga_attr);
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = blank;
    }
    vga_row = 0;
    vga_col = 0;
}

/*
 * vga_set_color — Set the active foreground and background color
 */
void vga_set_color(uint8_t fg, uint8_t bg) {
    vga_attr = make_attr(fg, bg);
}

/*
 * vga_putchar — Write a single character at the current cursor position
 * Handles newline (\n), carriage return (\r), tab (\t), and backspace (\b)
 */
void vga_putchar(char c) {
    switch (c) {
        case '\n':
            vga_col = 0;
            vga_row++;
            break;
        case '\r':
            vga_col = 0;
            break;
        case '\t':
            /* Align to next 4-column boundary */
            vga_col = (vga_col + 4) & ~3;
            if (vga_col >= VGA_WIDTH) {
                vga_col = 0;
                vga_row++;
            }
            break;
        case '\b':
            if (vga_col > 0) {
                vga_col--;
                vga_buffer[vga_row * VGA_WIDTH + vga_col] = make_entry(' ', vga_attr);
            }
            break;
        default:
            vga_buffer[vga_row * VGA_WIDTH + vga_col] = make_entry(c, vga_attr);
            vga_col++;
            if (vga_col >= VGA_WIDTH) {
                vga_col = 0;
                vga_row++;
            }
            break;
    }

    /* Scroll if we've gone past the last row */
    if (vga_row >= VGA_HEIGHT) {
        vga_scroll();
    }
}

/*
 * vga_print — Print a null-terminated string
 */
void vga_print(const char *str) {
    while (*str) {
        vga_putchar(*str++);
    }
}

/*
 * vga_print_hex — Print a 32-bit value in hexadecimal (0x prefixed)
 */
void vga_print_hex(uint32_t value) {
    const char hex_chars[] = "0123456789ABCDEF";
    char buf[11]; /* "0x" + 8 hex digits + null */
    buf[0] = '0';
    buf[1] = 'x';
    for (int i = 7; i >= 0; i--) {
        buf[2 + (7 - i)] = hex_chars[(value >> (i * 4)) & 0xF];
    }
    buf[10] = '\0';
    vga_print(buf);
}

/*
 * vga_print_dec — Print a signed 32-bit integer in decimal
 */
void vga_print_dec(int32_t value) {
    if (value < 0) {
        vga_putchar('-');
        value = -value;
    }
    if (value == 0) {
        vga_putchar('0');
        return;
    }

    char buf[12];
    int i = 0;
    while (value > 0) {
        buf[i++] = '0' + (value % 10);
        value /= 10;
    }
    /* Print in reverse */
    while (--i >= 0) {
        vga_putchar(buf[i]);
    }
}

/*
 * vga_printf — Minimal printf supporting %s, %d, %x, %c, %%
 *
 * Uses GCC's built-in va_list since we're freestanding (no <stdarg.h>).
 */
void vga_printf(const char *fmt, ...) {
    __builtin_va_list args;
    __builtin_va_start(args, fmt);

    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
                case 's': {
                    const char *s = __builtin_va_arg(args, const char *);
                    vga_print(s ? s : "(null)");
                    break;
                }
                case 'd': {
                    int32_t d = __builtin_va_arg(args, int32_t);
                    vga_print_dec(d);
                    break;
                }
                case 'x': {
                    uint32_t x = __builtin_va_arg(args, uint32_t);
                    vga_print_hex(x);
                    break;
                }
                case 'c': {
                    char c = (char)__builtin_va_arg(args, int);
                    vga_putchar(c);
                    break;
                }
                case '%':
                    vga_putchar('%');
                    break;
                default:
                    vga_putchar('%');
                    vga_putchar(*fmt);
                    break;
            }
        } else {
            vga_putchar(*fmt);
        }
        fmt++;
    }

    __builtin_va_end(args);
}
