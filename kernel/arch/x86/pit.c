/*
 * SnakeOS — Programmable Interval Timer (PIT) Driver
 *
 * Configures PIT channel 0 to fire IRQ 0 at 100Hz.
 * The timer IRQ handler increments a tick counter used for:
 *   - Uptime tracking
 *   - Process scheduling (preemptive timer-based)
 *   - sys_sleep() implementation
 *
 * PIT register map:
 *   0x40: Channel 0 data port
 *   0x43: Mode/Command register
 */

#include "pit.h"
#include "idt.h"
#include "io.h"
#include "vga.h"

/* PIT I/O ports */
#define PIT_CHANNEL0    0x40
#define PIT_CMD         0x43

/* PIT base oscillator frequency */
#define PIT_BASE_FREQ   1193182

/* Tick counter */
static volatile uint32_t tick_count = 0;

/*
 * pit_irq_handler — Called on every timer tick (IRQ 0 → IDT 32)
 */
static void pit_irq_handler(registers_t *regs) {
    (void)regs;
    tick_count++;
}

/*
 * pit_init — Configure PIT channel 0 for 100Hz square wave
 *
 * Command byte: 0x36 = Channel 0, lo/hi byte, mode 3 (square wave), binary
 */
void pit_init(void) {
    uint16_t divisor = PIT_BASE_FREQ / PIT_FREQUENCY;

    /* Send command: channel 0, access lo/hi, mode 3, binary */
    outb(PIT_CMD, 0x36);

    /* Send divisor (low byte first, then high byte) */
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFF));

    /* Register our handler for IRQ 0 (IDT entry 32) */
    register_interrupt_handler(32, pit_irq_handler);
}

/*
 * pit_get_ticks — Return the number of timer ticks since boot
 */
uint32_t pit_get_ticks(void) {
    return tick_count;
}
