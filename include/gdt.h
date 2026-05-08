#ifndef SNAKEOS_GDT_H
#define SNAKEOS_GDT_H

#include "types.h"

/*
 * SnakeOS — Global Descriptor Table (GDT)
 *
 * The GDT defines the memory segments that the CPU uses in protected mode.
 * We use a flat memory model: both code and data segments span the entire
 * 4GB address space. This effectively "disables" segmentation in favor of
 * paging (which we'll set up later).
 *
 * GDT Layout:
 *   Entry 0: Null descriptor (required by x86)
 *   Entry 1: Kernel code segment (Ring 0, execute/read, 0x00000000–0xFFFFFFFF)
 *   Entry 2: Kernel data segment (Ring 0, read/write, 0x00000000–0xFFFFFFFF)
 *   Entry 3: User code segment   (Ring 3, execute/read, 0x00000000–0xFFFFFFFF)
 *   Entry 4: User data segment   (Ring 3, read/write, 0x00000000–0xFFFFFFFF)
 */

/* Number of GDT entries */
#define GDT_ENTRIES 5

/* Segment selectors (byte offset into GDT) */
#define KERNEL_CODE_SEG  0x08   /* Entry 1 * 8 bytes */
#define KERNEL_DATA_SEG  0x10   /* Entry 2 * 8 bytes */
#define USER_CODE_SEG    0x18   /* Entry 3 * 8 bytes */
#define USER_DATA_SEG    0x20   /* Entry 4 * 8 bytes */

/*
 * GDT Entry — 8 bytes
 *
 * The x86 GDT entry format is intentionally convoluted (legacy from 286).
 * The base address and limit are split across non-contiguous fields.
 *
 *  Byte 0-1:  Limit (bits 0–15)
 *  Byte 2-4:  Base (bits 0–23)
 *  Byte 5:    Access byte
 *  Byte 6:    Flags (4 bits) + Limit (bits 16–19)
 *  Byte 7:    Base (bits 24–31)
 */
typedef struct __attribute__((packed)) {
    uint16_t limit_low;     /* Lower 16 bits of the limit */
    uint16_t base_low;      /* Lower 16 bits of the base */
    uint8_t  base_middle;   /* Next 8 bits of the base (bits 16–23) */
    uint8_t  access;        /* Access flags: Present, DPL, Type */
    uint8_t  granularity;   /* Flags + upper 4 bits of limit */
    uint8_t  base_high;     /* Last 8 bits of the base (bits 24–31) */
} gdt_entry_t;

/*
 * GDT Pointer — loaded with LGDT instruction
 */
typedef struct __attribute__((packed)) {
    uint16_t limit;         /* Size of the GDT minus 1 */
    uint32_t base;          /* Linear address of the GDT */
} gdt_ptr_t;

/* Public API */
void gdt_init(void);

/* Assembly routine to load the GDT and reload segment registers */
extern void gdt_flush(uint32_t gdt_ptr);

#endif /* SNAKEOS_GDT_H */
