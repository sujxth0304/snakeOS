#ifndef SNAKEOS_PMM_H
#define SNAKEOS_PMM_H

#include "types.h"
#include "multiboot.h"

/*
 * SnakeOS — Physical Memory Manager (PMM)
 *
 * Manages physical memory using a bitmap allocator.
 * One bit per 4KB physical frame: 0 = free, 1 = used.
 *
 * For 128MB RAM: 32,768 frames → 4,096 bytes bitmap (tiny).
 *
 * The PMM is initialized from the Multiboot memory map, which tells
 * us which physical regions are usable. We mark everything as used
 * first, then free the available regions, then re-mark the kernel
 * and bitmap themselves as used (so we don't allocate over ourselves).
 */

/* Page size: 4KB */
#define PAGE_SIZE       4096
#define PAGE_SHIFT      12      /* log2(4096) = 12 */

/* Maximum physical memory we support: 128MB */
#define MAX_MEMORY      (128 * 1024 * 1024)
#define MAX_FRAMES      (MAX_MEMORY / PAGE_SIZE)

/* Convert between physical addresses and frame indices */
#define ADDR_TO_FRAME(addr)     ((addr) >> PAGE_SHIFT)
#define FRAME_TO_ADDR(frame)    ((frame) << PAGE_SHIFT)

/* Public API */
void     pmm_init(multiboot_info_t *mboot);
uint32_t pmm_alloc_page(void);
void     pmm_free_page(uint32_t phys_addr);
uint32_t pmm_used_pages(void);
uint32_t pmm_free_pages(void);
uint32_t pmm_total_pages(void);

#endif /* SNAKEOS_PMM_H */
