/*
 * SnakeOS — PS/2 Keyboard Driver
 *
 * Translates PS/2 scancode set 1 make codes to ASCII using a simple lookup
 * table. Key releases (bit 7 set) update shift state but are otherwise ignored.
 * Characters are queued in a 64-byte ring buffer; the VGA driver echoes them.
 */

#include "keyboard.h"
#include "idt.h"
#include "pic.h"
#include "io.h"
#include "vga.h"

#define KB_DATA_PORT    0x60

/* Ring buffer */
#define KB_BUF_SIZE     64
static char     kb_buf[KB_BUF_SIZE];
static uint32_t kb_head = 0;   /* next write position */
static uint32_t kb_tail = 0;   /* next read position */

static int shift_held = 0;

/* Scancode set 1 — unshifted */
static const char sc_normal[128] = {
    0,    0,   '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-',  '=',
    '\b', '\t','q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[',  ']',
    '\n', 0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0,    '\\','z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,    '*',
    0,    ' ', 0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,    0,
    0,    0,   0,   0,   '-', 0,   0,   0,   '+', 0,   0,   0,   0,    0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,    0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,    0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,    0,
    0,    0,
};

/* Scancode set 1 — shifted */
static const char sc_shifted[128] = {
    0,    0,   '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_',  '+',
    '\b', '\t','Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{',  '}',
    '\n', 0,   'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"',  '~',
    0,    '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,    '*',
    0,    ' ', 0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,    0,
    0,    0,   0,   0,   '-', 0,   0,   0,   '+', 0,   0,   0,   0,    0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,    0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,    0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,    0,
    0,    0,
};

/* Left/right shift scancodes */
#define SC_LSHIFT_MAKE  0x2A
#define SC_RSHIFT_MAKE  0x36
#define SC_LSHIFT_BREAK 0xAA
#define SC_RSHIFT_BREAK 0xB6

static void kb_handler(registers_t *regs) {
    (void)regs;

    uint8_t scancode = inb(KB_DATA_PORT);
    uint8_t make = scancode & 0x7F;
    int     release = (scancode & 0x80) != 0;

    /* Track shift state */
    if (make == SC_LSHIFT_MAKE || make == SC_RSHIFT_MAKE) {
        shift_held = !release;
        return;
    }
    if (release)
        return;

    const char *table = shift_held ? sc_shifted : sc_normal;
    if (make >= 128 || table[make] == 0)
        return;

    char c = table[make];

    /* Enqueue if buffer not full */
    uint32_t next = (kb_head + 1) % KB_BUF_SIZE;
    if (next != kb_tail) {
        kb_buf[kb_head] = c;
        kb_head = next;
    }

    /* Echo to VGA */
    char str[2] = {c, 0};
    vga_print(str);
}

void keyboard_init(void) {
    register_interrupt_handler(33, kb_handler);  /* IRQ 1 → IDT 33 */
}

int keyboard_haskey(void) {
    return kb_head != kb_tail;
}

char keyboard_getchar(void) {
    if (!keyboard_haskey())
        return 0;
    char c = kb_buf[kb_tail];
    kb_tail = (kb_tail + 1) % KB_BUF_SIZE;
    return c;
}
