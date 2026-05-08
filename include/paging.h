#ifndef SNAKEOS_PAGING_H
#define SNAKEOS_PAGING_H

#include "types.h"

/*
 * SnakeOS — Paging Subsystem
 *
 * x86 uses a two-level page table structure:
 *   Page Directory (1024 entries) → Page Tables (1024 entries each) → Physical Frame
 *
 * Each entry is 4 bytes. A page directory covers the full 4GB address space:
 *   1024 PD entries × 1024 PT entries × 4KB pages = 4GB
 *
 * Entry flags (lower 12 bits, same for PDE and PTE):
 *   Bit 0: Present
 *   Bit 1: Read/Write (0 = read-only, 1 = writable)
 *   Bit 2: User/Supervisor (0 = kernel-only, 1 = user accessible)
 *   Bits 12-31: Physical address of page table / frame (4KB aligned)
 */

/* Page entry flags */
#define PAGE_PRESENT    0x001
#define PAGE_WRITABLE   0x002
#define PAGE_USER       0x004
#define PAGE_WRITETHROUGH 0x008
#define PAGE_NOCACHE    0x010
#define PAGE_ACCESSED   0x020
#define PAGE_DIRTY      0x040
#define PAGE_SIZE_4MB   0x080   /* Page Size bit (in PDE only) */

/* Page table structure sizes */
#define PAGES_PER_TABLE 1024
#define TABLES_PER_DIR  1024

/* Extract page directory index (bits 22-31) and page table index (bits 12-21) */
#define PD_INDEX(vaddr)   (((uint32_t)(vaddr)) >> 22)
#define PT_INDEX(vaddr)   ((((uint32_t)(vaddr)) >> 12) & 0x3FF)

/* Public API */
void paging_init(void);
void paging_map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags);
uint32_t paging_get_physical(uint32_t virt_addr);

#endif /* SNAKEOS_PAGING_H */
