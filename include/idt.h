#ifndef SNAKEOS_IDT_H
#define SNAKEOS_IDT_H

#include "types.h"

/*
 * SnakeOS — Interrupt Descriptor Table (IDT)
 *
 * The IDT tells the CPU where to find the handler for each interrupt:
 *   Entries 0–31:   CPU exceptions (divide error, page fault, etc.)
 *   Entries 32–47:  Hardware IRQs (remapped from 0–15 via PIC)
 *   Entry 128:      System call (int 0x80)
 *
 * Each entry is 8 bytes and contains:
 *   - Offset (32-bit handler address, split across two fields)
 *   - Segment selector (which GDT entry to use — always kernel code)
 *   - Type/attributes (gate type, DPL, present bit)
 *
 * Gate types:
 *   0xE = 32-bit interrupt gate (clears IF — interrupts disabled in handler)
 *   0xF = 32-bit trap gate (IF unchanged — interrupts stay enabled)
 */

#define IDT_ENTRIES 256

/* IDT gate type constants */
#define IDT_GATE_INT32   0x8E    /* P=1, DPL=0, type=0xE (interrupt gate) */
#define IDT_GATE_TRAP32  0x8F    /* P=1, DPL=0, type=0xF (trap gate) */
#define IDT_GATE_USER    0xEE    /* P=1, DPL=3, type=0xE (user-callable) */

/*
 * IDT Entry — 8 bytes
 */
typedef struct __attribute__((packed)) {
    uint16_t offset_low;    /* Lower 16 bits of handler address */
    uint16_t selector;      /* Kernel code segment selector */
    uint8_t  zero;          /* Always 0 */
    uint8_t  type_attr;     /* Type and attributes */
    uint16_t offset_high;   /* Upper 16 bits of handler address */
} idt_entry_t;

/*
 * IDT Pointer — loaded with LIDT instruction
 */
typedef struct __attribute__((packed)) {
    uint16_t limit;         /* Size of the IDT minus 1 */
    uint32_t base;          /* Linear address of the IDT */
} idt_ptr_t;

/*
 * Registers pushed by ISR/IRQ stubs
 * This struct matches the exact stack layout after our assembly stubs
 * push all registers and the interrupt number.
 */
typedef struct {
    /* Pushed by our assembly stub (pusha) */
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    /* Pushed by our assembly stub */
    uint32_t int_no, err_code;
    /* Pushed by the CPU automatically */
    uint32_t eip, cs, eflags, user_esp, ss;
} registers_t;

/* ISR/IRQ handler function type */
typedef void (*interrupt_handler_t)(registers_t *regs);

/* Public API */
void idt_init(void);
void idt_set_gate(uint8_t num, uint32_t handler, uint16_t selector, uint8_t type_attr);
void register_interrupt_handler(uint8_t n, interrupt_handler_t handler);

/* Assembly routine to load the IDT */
extern void idt_flush(uint32_t idt_ptr);

#endif /* SNAKEOS_IDT_H */
