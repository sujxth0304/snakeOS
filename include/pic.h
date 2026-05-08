#ifndef SNAKEOS_PIC_H
#define SNAKEOS_PIC_H

#include "types.h"

/*
 * SnakeOS — 8259 Programmable Interrupt Controller (PIC)
 *
 * The x86 has two cascaded 8259 PICs:
 *   Master PIC: IRQ 0–7 (I/O ports 0x20, 0x21)
 *   Slave PIC:  IRQ 8–15 (I/O ports 0xA0, 0xA1)
 *
 * By default, the BIOS maps IRQs to IDT entries 0–15, which conflicts
 * with CPU exceptions. We remap them to 32–47.
 */

/* PIC I/O ports */
#define PIC1_CMD    0x20    /* Master PIC command port */
#define PIC1_DATA   0x21    /* Master PIC data port */
#define PIC2_CMD    0xA0    /* Slave PIC command port */
#define PIC2_DATA   0xA1    /* Slave PIC data port */

/* PIC commands */
#define PIC_EOI     0x20    /* End-of-Interrupt command */

/* Remap offsets */
#define PIC1_OFFSET 0x20    /* IRQ 0–7  → IDT 32–39 */
#define PIC2_OFFSET 0x28    /* IRQ 8–15 → IDT 40–47 */

/* Public API */
void pic_init(void);
void pic_send_eoi(uint8_t irq);
void pic_set_mask(uint8_t irq);
void pic_clear_mask(uint8_t irq);

#endif /* SNAKEOS_PIC_H */
