/*
 * SnakeOS — Paging Subsystem
 *
 * Implements x86 two-level paging:
 *   1. Identity-maps the first 4MB (kernel physical location)
 *   2. Enables paging by setting CR0.PG
 *
 * For this milestone (pre-higher-half), the kernel stays identity-mapped
 * at its physical address (1MB+). The higher-half mapping (0xC0000000)
 * will be added when we transition the linker script in a future phase.
 *
 * Page directory and initial page tables are statically allocated in BSS
 * to avoid chicken-and-egg problems with the PMM during early boot.
 */

#include "paging.h"
#include "pmm.h"
#include "vga.h"

/* ---------- Page structures ---------- */

/*
 * We statically allocate the page directory and 4 initial page tables.
 * These must be 4KB-aligned (the CPU reads the top 20 bits as a physical address).
 *
 * 4 page tables × 1024 entries × 4KB pages = 16MB of mappable space.
 */
static uint32_t page_directory[TABLES_PER_DIR]  __attribute__((aligned(4096)));
static uint32_t first_page_table[PAGES_PER_TABLE] __attribute__((aligned(4096)));

/* ---------- Internal helpers ---------- */

/*
 * flush_tlb_single — Invalidate a single TLB entry
 * After changing a page table entry, the CPU's TLB cache may still hold
 * the old mapping. INVLPG flushes the entry for a specific address.
 */
static inline void flush_tlb_single(uint32_t vaddr) {
    __asm__ volatile("invlpg (%0)" : : "r"(vaddr) : "memory");
}

/*
 * load_page_directory — Write the physical address of the page directory to CR3
 * The CPU reads CR3 to find the page directory on every memory access.
 */
static inline void load_page_directory(uint32_t *dir) {
    __asm__ volatile("mov %0, %%cr3" : : "r"(dir));
}

/*
 * enable_paging — Set the PG bit (bit 31) in CR0 to enable paging
 * After this instruction, ALL memory accesses go through the page tables.
 */
static inline void enable_paging(void) {
    uint32_t cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;   /* Set PG bit */
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0));
}

/* ---------- Public API ---------- */

/*
 * paging_init — Set up page tables and enable paging
 *
 * Strategy:
 *   1. Clear the page directory (all entries not-present)
 *   2. Identity-map the first 4MB using one page table
 *      (covers kernel at 1MB, VGA buffer at 0xB8000, etc.)
 *   3. Install the page table in the page directory
 *   4. Load CR3 with the page directory address
 *   5. Enable paging by setting CR0.PG
 */
void paging_init(void) {
    /* Step 1: Clear the page directory */
    for (int i = 0; i < TABLES_PER_DIR; i++) {
        page_directory[i] = 0x00000002;   /* Not present, writable */
    }

    /* Step 2: Identity-map the first 4MB */
    for (int i = 0; i < PAGES_PER_TABLE; i++) {
        /* Map virtual address (i * 4KB) → physical address (i * 4KB) */
        first_page_table[i] = (i * PAGE_SIZE) | PAGE_PRESENT | PAGE_WRITABLE;
    }

    /* Step 3: Install the page table at PD index 0 (covers 0x00000000–0x003FFFFF) */
    page_directory[0] = ((uint32_t)first_page_table) | PAGE_PRESENT | PAGE_WRITABLE;

    /* Step 4: Load the page directory into CR3 */
    load_page_directory(page_directory);

    /* Step 5: Enable paging */
    enable_paging();
}

/*
 * paging_map_page — Map a single virtual page to a physical frame
 *
 * If the page table for this virtual address doesn't exist yet,
 * allocate one from the PMM.
 *
 * @param virt_addr  Virtual address to map (will be page-aligned)
 * @param phys_addr  Physical address to map to (must be page-aligned)
 * @param flags      Page flags (PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER etc.)
 */
void paging_map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags) {
    uint32_t pd_idx = PD_INDEX(virt_addr);
    uint32_t pt_idx = PT_INDEX(virt_addr);

    /* Check if the page table exists */
    if (!(page_directory[pd_idx] & PAGE_PRESENT)) {
        /* Allocate a new page table from the PMM */
        uint32_t pt_phys = pmm_alloc_page();
        if (pt_phys == 0) {
            vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
            vga_print("  [PAGE] ERROR: Out of memory for page table!\n");
            return;
        }

        /* Zero out the new page table */
        uint32_t *pt = (uint32_t *)pt_phys;
        for (int i = 0; i < PAGES_PER_TABLE; i++) {
            pt[i] = 0;
        }

        /* Install it in the page directory */
        page_directory[pd_idx] = pt_phys | PAGE_PRESENT | PAGE_WRITABLE | flags;
    }

    /* Get the page table address (strip flags from PDE) */
    uint32_t *page_table = (uint32_t *)(page_directory[pd_idx] & 0xFFFFF000);

    /* Set the page table entry */
    page_table[pt_idx] = (phys_addr & 0xFFFFF000) | (flags | PAGE_PRESENT);

    /* Flush the TLB for this address */
    flush_tlb_single(virt_addr);
}

/*
 * paging_get_physical — Translate a virtual address to its physical address
 *
 * @param virt_addr  Virtual address to translate
 * @return           Physical address, or 0 if not mapped
 */
uint32_t paging_get_physical(uint32_t virt_addr) {
    uint32_t pd_idx = PD_INDEX(virt_addr);
    uint32_t pt_idx = PT_INDEX(virt_addr);

    if (!(page_directory[pd_idx] & PAGE_PRESENT)) {
        return 0;   /* Page table not present */
    }

    uint32_t *page_table = (uint32_t *)(page_directory[pd_idx] & 0xFFFFF000);

    if (!(page_table[pt_idx] & PAGE_PRESENT)) {
        return 0;   /* Page not present */
    }

    return (page_table[pt_idx] & 0xFFFFF000) + (virt_addr & 0xFFF);
}
