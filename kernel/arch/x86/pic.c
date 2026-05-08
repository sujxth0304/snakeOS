/*
 * SnakeOS — 8259 PIC Initialization and Management
 *
 * The PC has two 8259 PICs in a master-slave cascade configuration.
 * We need to remap them so hardware IRQs don't collide with CPU exceptions.
 *
 * Initialization Command Words (ICW):
 *   ICW1: Begin initialization + settings
 *   ICW2: Interrupt vector offset (where to remap)
 *   ICW3: Cascade configuration (which line connects slave)
 *   ICW4: Mode settings (8086 mode)
 *
 * After initialization, we mask all IRQs except the ones we need.
 */

#include "pic.h"
#include "io.h"

/* ---------- Public API ---------- */

/*
 * pic_init — Remap the PICs and mask all IRQs
 *
 * ICW sequence remaps:
 *   Master PIC: IRQ 0–7 → IDT 32–39
 *   Slave PIC:  IRQ 8–15 → IDT 40–47
 */
void pic_init(void) {
    /* Save current masks */
    uint8_t mask1 = inb(PIC1_DATA);
    uint8_t mask2 = inb(PIC2_DATA);

    /* ICW1: Start initialization sequence (cascade mode, ICW4 needed) */
    outb(PIC1_CMD, 0x11);  io_wait();
    outb(PIC2_CMD, 0x11);  io_wait();

    /* ICW2: Set interrupt vector offsets */
    outb(PIC1_DATA, PIC1_OFFSET);  io_wait();  /* Master: IRQ 0 → IDT 32 */
    outb(PIC2_DATA, PIC2_OFFSET);  io_wait();  /* Slave:  IRQ 8 → IDT 40 */

    /* ICW3: Cascade configuration */
    outb(PIC1_DATA, 0x04);  io_wait();  /* Master: slave on IRQ 2 (bit 2) */
    outb(PIC2_DATA, 0x02);  io_wait();  /* Slave:  cascade identity = 2 */

    /* ICW4: 8086 mode, normal EOI */
    outb(PIC1_DATA, 0x01);  io_wait();
    outb(PIC2_DATA, 0x01);  io_wait();

    /* Restore saved masks (or mask all) */
    (void)mask1;
    (void)mask2;
    outb(PIC1_DATA, 0xFC);  /* Unmask IRQ 0 (timer) and IRQ 1 (keyboard) */
    outb(PIC2_DATA, 0xFF);  /* Mask all slave IRQs for now */
}

/*
 * pic_send_eoi — Send End-of-Interrupt to the appropriate PIC
 */
void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_CMD, PIC_EOI);  /* Slave PIC */
    }
    outb(PIC1_CMD, PIC_EOI);      /* Master PIC (always) */
}

/*
 * pic_set_mask — Mask (disable) a specific IRQ line
 */
void pic_set_mask(uint8_t irq) {
    uint16_t port;
    if (irq < 8) {
        port = PIC1_DATA;
    } else {
        port = PIC2_DATA;
        irq -= 8;
    }
    uint8_t mask = inb(port) | (1 << irq);
    outb(port, mask);
}

/*
 * pic_clear_mask — Unmask (enable) a specific IRQ line
 */
void pic_clear_mask(uint8_t irq) {
    uint16_t port;
    if (irq < 8) {
        port = PIC1_DATA;
    } else {
        port = PIC2_DATA;
        irq -= 8;
    }
    uint8_t mask = inb(port) & ~(1 << irq);
    outb(port, mask);
}
