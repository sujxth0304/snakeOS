#ifndef SNAKEOS_PIT_H
#define SNAKEOS_PIT_H

#include "types.h"

/*
 * SnakeOS — Programmable Interval Timer (PIT)
 *
 * The 8253/8254 PIT generates periodic interrupts (IRQ 0 → IDT 32).
 * We configure channel 0 at 100Hz for the scheduler tick.
 *
 * Base frequency: 1,193,182 Hz
 * Divisor = base_freq / desired_freq
 * For 100Hz: divisor = 11,932
 */

#define PIT_FREQUENCY   100     /* Hz — scheduler tick rate */

/* Public API */
void     pit_init(void);
uint32_t pit_get_ticks(void);

#endif /* SNAKEOS_PIT_H */
