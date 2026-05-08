/*
 * SnakeOS — Global Descriptor Table (GDT) Implementation
 *
 * Sets up a flat memory model with 5 segments:
 *   0: Null descriptor
 *   1: Kernel code (Ring 0)
 *   2: Kernel data (Ring 0)
 *   3: User code (Ring 3)
 *   4: User data (Ring 3)
 *
 * All segments span the full 4GB address space. This effectively
 * "disables" segmentation — memory protection is handled by paging.
 */

#include "gdt.h"

/* GDT array and pointer */
static gdt_entry_t gdt[GDT_ENTRIES];
static gdt_ptr_t   gdt_pointer;

/*
 * gdt_set_entry — Encode a GDT entry
 *
 * The x86 GDT format splits the base and limit across non-contiguous
 * bit fields (a legacy of backward compatibility with the 80286).
 *
 * @param index  GDT entry index (0–4)
 * @param base   32-bit segment base address
 * @param limit  20-bit segment limit (in 4KB granularity units)
 * @param access Access byte (Present | DPL | Type)
 * @param flags  Granularity flags (4KB pages, 32-bit protected mode)
 */
static void gdt_set_entry(int index, uint32_t base, uint32_t limit,
                           uint8_t access, uint8_t flags) {
    gdt[index].base_low    = (uint16_t)(base & 0xFFFF);
    gdt[index].base_middle = (uint8_t)((base >> 16) & 0xFF);
    gdt[index].base_high   = (uint8_t)((base >> 24) & 0xFF);

    gdt[index].limit_low   = (uint16_t)(limit & 0xFFFF);
    gdt[index].granularity  = (uint8_t)((limit >> 16) & 0x0F);
    gdt[index].granularity |= (flags & 0xF0);

    gdt[index].access = access;
}

/*
 * gdt_init — Initialize the GDT with flat memory model and load it
 *
 * Access byte breakdown:
 *   Bit 7:    Present (1 = valid segment)
 *   Bit 5-6:  DPL (Descriptor Privilege Level: 0 = kernel, 3 = user)
 *   Bit 4:    Descriptor type (1 = code/data, 0 = system)
 *   Bit 3:    Executable (1 = code, 0 = data)
 *   Bit 2:    Direction/Conforming
 *   Bit 1:    Read/Write (code: readable, data: writable)
 *   Bit 0:    Accessed (set by CPU)
 *
 * Flags (upper nibble of granularity byte):
 *   Bit 7:    Granularity (1 = 4KB pages, 0 = 1 byte)
 *   Bit 6:    Size (1 = 32-bit protected mode, 0 = 16-bit)
 *   Bit 5-4:  Reserved (0)
 */
void gdt_init(void) {
    /* Set up the GDT pointer */
    gdt_pointer.limit = (sizeof(gdt_entry_t) * GDT_ENTRIES) - 1;
    gdt_pointer.base  = (uint32_t)&gdt;

    /* Entry 0: Null descriptor — required by the CPU */
    gdt_set_entry(0, 0, 0, 0, 0);

    /*
     * Entry 1: Kernel Code Segment
     * Base: 0x00000000, Limit: 0xFFFFF (4GB with 4KB granularity)
     * Access: 0x9A = 1|00|1|1|0|1|0
     *   Present=1, DPL=0 (kernel), Type=1, Exec=1, Conform=0, Read=1, Accessed=0
     * Flags: 0xCF = Granularity=1 (4KB), Size=1 (32-bit)
     */
    gdt_set_entry(1, 0x00000000, 0xFFFFF, 0x9A, 0xCF);

    /*
     * Entry 2: Kernel Data Segment
     * Access: 0x92 = 1|00|1|0|0|1|0
     *   Present=1, DPL=0 (kernel), Type=1, Exec=0, Dir=0, Write=1, Accessed=0
     */
    gdt_set_entry(2, 0x00000000, 0xFFFFF, 0x92, 0xCF);

    /*
     * Entry 3: User Code Segment
     * Access: 0xFA = 1|11|1|1|0|1|0
     *   Present=1, DPL=3 (user), Type=1, Exec=1, Conform=0, Read=1, Accessed=0
     */
    gdt_set_entry(3, 0x00000000, 0xFFFFF, 0xFA, 0xCF);

    /*
     * Entry 4: User Data Segment
     * Access: 0xF2 = 1|11|1|0|0|1|0
     *   Present=1, DPL=3 (user), Type=1, Exec=0, Dir=0, Write=1, Accessed=0
     */
    gdt_set_entry(4, 0x00000000, 0xFFFFF, 0xF2, 0xCF);

    /* Load the GDT and reload all segment registers */
    gdt_flush((uint32_t)&gdt_pointer);
}
