/*
 * SnakeOS — Physical Memory Manager (PMM)
 *
 * Bitmap-based physical page frame allocator.
 *
 * Algorithm:
 *   1. Mark ALL frames as used (safe default)
 *   2. Parse multiboot memory map, free regions marked "available"
 *   3. Re-mark the kernel image region as used
 *   4. Re-mark the bitmap itself as used
 *
 * This conservative approach ensures we never accidentally allocate
 * frames that overlap with the kernel, BIOS, or hardware regions.
 *
 * Allocation uses first-fit: scan the bitmap for the first free bit.
 * This is O(n) but perfectly fine for a hobby kernel.
 */

#include "pmm.h"
#include "vga.h"

/* ---------- Bitmap storage ---------- */

/*
 * Bitmap: one bit per 4KB frame.
 * For 128MB: 32,768 frames / 8 bits-per-byte = 4,096 bytes.
 * Bit = 1 means USED, bit = 0 means FREE.
 */
static uint32_t bitmap[MAX_FRAMES / 32];

/* Statistics */
static uint32_t total_frames = 0;
static uint32_t used_frames  = 0;

/* ---------- Bitmap helpers ---------- */

static inline void bitmap_set(uint32_t frame) {
    bitmap[frame / 32] |= (1 << (frame % 32));
}

static inline void bitmap_clear(uint32_t frame) {
    bitmap[frame / 32] &= ~(1 << (frame % 32));
}

static inline bool bitmap_test(uint32_t frame) {
    return (bitmap[frame / 32] & (1 << (frame % 32))) != 0;
}

/* ---------- External linker symbols ---------- */

/*
 * These are defined in linker.ld. They mark the start and end of the
 * kernel binary in physical memory, so we can avoid allocating over it.
 */
extern uint32_t __kernel_start;
extern uint32_t __kernel_end;

/* ---------- Public API ---------- */

/*
 * pmm_init — Initialize the physical memory manager
 *
 * Parses the multiboot memory map to discover usable physical RAM.
 * Marks all frames as used, then frees available regions, then
 * protects the kernel and low memory.
 *
 * @param mboot  Pointer to the multiboot information structure
 */
void pmm_init(multiboot_info_t *mboot) {
    /* Step 1: Mark ALL frames as used (safe default) */
    for (uint32_t i = 0; i < MAX_FRAMES / 32; i++) {
        bitmap[i] = 0xFFFFFFFF;
    }
    total_frames = MAX_FRAMES;
    used_frames  = MAX_FRAMES;

    /* Step 2: Check if memory map is available */
    if (!(mboot->flags & MULTIBOOT_FLAG_MMAP)) {
        vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
        vga_print("  [PMM ] ERROR: No memory map from bootloader!\n");
        return;
    }

    /* Step 3: Parse the memory map, free available regions */
    multiboot_mmap_entry_t *mmap = (multiboot_mmap_entry_t *)mboot->mmap_addr;
    multiboot_mmap_entry_t *mmap_end = (multiboot_mmap_entry_t *)
        (mboot->mmap_addr + mboot->mmap_length);

    while (mmap < mmap_end) {
        if (mmap->type == MULTIBOOT_MMAP_TYPE_AVAILABLE) {
            /* Free each frame in this available region */
            uint64_t region_start = mmap->base_addr;
            uint64_t region_end   = mmap->base_addr + mmap->length;

            /* Align start up to next page boundary */
            if (region_start & (PAGE_SIZE - 1)) {
                region_start = (region_start + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
            }

            for (uint64_t addr = region_start; addr + PAGE_SIZE <= region_end; addr += PAGE_SIZE) {
                /* Skip frames beyond our supported range */
                if (addr >= MAX_MEMORY) break;

                uint32_t frame = ADDR_TO_FRAME((uint32_t)addr);
                bitmap_clear(frame);
                used_frames--;
            }
        }

        /* Advance to next entry: size field + sizeof(size) */
        mmap = (multiboot_mmap_entry_t *)
            ((uint32_t)mmap + mmap->size + sizeof(mmap->size));
    }

    /* Step 4: Protect low memory (first 1MB: BIOS, VGA, real-mode) */
    for (uint32_t frame = 0; frame < ADDR_TO_FRAME(0x100000); frame++) {
        if (!bitmap_test(frame)) {
            bitmap_set(frame);
            used_frames++;
        }
    }

    /* Step 5: Protect the kernel image */
    uint32_t kernel_start_frame = ADDR_TO_FRAME((uint32_t)&__kernel_start);
    uint32_t kernel_end_frame   = ADDR_TO_FRAME((uint32_t)&__kernel_end) + 1;

    for (uint32_t frame = kernel_start_frame; frame < kernel_end_frame; frame++) {
        if (!bitmap_test(frame)) {
            bitmap_set(frame);
            used_frames++;
        }
    }
}

/*
 * pmm_alloc_page — Allocate a single 4KB physical page frame
 *
 * Uses first-fit: scans the bitmap for the first free bit.
 *
 * @return  Physical address of the allocated frame, or 0 on failure
 */
uint32_t pmm_alloc_page(void) {
    for (uint32_t i = 0; i < MAX_FRAMES / 32; i++) {
        /* Skip fully-used dwords (all bits set) */
        if (bitmap[i] == 0xFFFFFFFF) continue;

        /* Find the first free bit in this dword */
        for (uint32_t bit = 0; bit < 32; bit++) {
            if (!(bitmap[i] & (1 << bit))) {
                uint32_t frame = i * 32 + bit;
                bitmap_set(frame);
                used_frames++;
                return FRAME_TO_ADDR(frame);
            }
        }
    }

    /* Out of memory */
    return 0;
}

/*
 * pmm_free_page — Free a previously allocated physical page frame
 *
 * @param phys_addr  Physical address of the frame to free (must be page-aligned)
 */
void pmm_free_page(uint32_t phys_addr) {
    uint32_t frame = ADDR_TO_FRAME(phys_addr);

    /* Safety: don't free a frame that's already free */
    if (!bitmap_test(frame)) return;

    bitmap_clear(frame);
    used_frames--;
}

/*
 * pmm_used_pages — Return the count of used frames
 */
uint32_t pmm_used_pages(void) {
    return used_frames;
}

/*
 * pmm_free_pages — Return the count of free frames
 */
uint32_t pmm_free_pages(void) {
    return total_frames - used_frames;
}

/*
 * pmm_total_pages — Return the total number of frames
 */
uint32_t pmm_total_pages(void) {
    return total_frames;
}
