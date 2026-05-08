/*
 * SnakeOS — Kernel Heap Allocator (kmalloc / kfree)
 *
 * A simple first-fit free-list allocator for kernel dynamic memory.
 *
 * Design:
 *   - Maintains a linked list of free blocks
 *   - Each block has a header: { size, next_free, is_free }
 *   - kmalloc() walks the free list for the first block that fits
 *   - If no block fits, requests a new page from the PMM
 *   - kfree() marks a block as free and adds it back to the free list
 *
 * Limitations (acceptable for a hobby kernel):
 *   - No coalescing of adjacent free blocks
 *   - No splitting of large blocks (wastes memory for small allocs)
 *   - Pages are never returned to the PMM
 *
 * The heap starts at a fixed address (0x200000 = 2MB) and grows upward
 * by requesting pages from the PMM as needed.
 */

#include "kmalloc.h"
#include "pmm.h"
#include "vga.h"

/* ---------- Constants ---------- */

/* Heap starts at 2MB (above kernel, below the 4MB identity-mapped region) */
#define HEAP_START  0x200000

/* Alignment: all allocations are 8-byte aligned */
#define ALIGNMENT   8
#define ALIGN(x)    (((x) + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1))

/* ---------- Block header ---------- */

typedef struct block_header {
    size_t size;                    /* Size of the usable area (excluding header) */
    struct block_header *next;      /* Next block in the free list */
    bool is_free;                   /* True if this block is available */
} block_header_t;

#define HEADER_SIZE ALIGN(sizeof(block_header_t))

/* ---------- State ---------- */

static block_header_t *free_list = NULL;  /* Head of the free list */
static uint32_t heap_end = HEAP_START;    /* Current end of the heap */

/* ---------- Internal helpers ---------- */

/*
 * expand_heap — Request a new page from the PMM and add it to the free list
 *
 * @param min_size  Minimum usable size needed (will allocate full pages)
 * @return          Pointer to the new block header, or NULL on failure
 */
static block_header_t *expand_heap(size_t min_size) {
    /* Calculate how many pages we need */
    size_t total_needed = HEADER_SIZE + min_size;
    uint32_t pages_needed = (total_needed + PAGE_SIZE - 1) / PAGE_SIZE;

    /* Allocate pages from the PMM */
    uint32_t block_addr = heap_end;
    for (uint32_t i = 0; i < pages_needed; i++) {
        uint32_t phys_page = pmm_alloc_page();
        if (phys_page == 0) {
            return NULL;  /* Out of physical memory */
        }
        /* Since we're identity-mapped in the first 4MB, the physical address
         * IS the virtual address. For a higher-half kernel, we'd need to
         * map the page into virtual address space first. */
        heap_end += PAGE_SIZE;
    }

    /* Create a free block header at the start of the new region */
    block_header_t *block = (block_header_t *)block_addr;
    block->size    = (pages_needed * PAGE_SIZE) - HEADER_SIZE;
    block->next    = NULL;
    block->is_free = true;

    /* Add to the free list */
    if (free_list == NULL) {
        free_list = block;
    } else {
        /* Append to end of free list */
        block_header_t *current = free_list;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = block;
    }

    return block;
}

/* ---------- Public API ---------- */

/*
 * kmalloc_init — Initialize the kernel heap
 *
 * Allocates the first page and sets up the initial free block.
 */
void kmalloc_init(void) {
    free_list = NULL;
    heap_end  = HEAP_START;

    /* Pre-allocate one page for the initial heap */
    expand_heap(PAGE_SIZE - HEADER_SIZE);
}

/*
 * kmalloc — Allocate 'size' bytes of kernel memory
 *
 * Uses first-fit: walks the free list for the first block large enough.
 * If none found, expands the heap with new pages from the PMM.
 *
 * @param size  Number of bytes to allocate
 * @return      Pointer to the allocated memory, or NULL on failure
 */
void *kmalloc(size_t size) {
    if (size == 0) return NULL;

    size = ALIGN(size);  /* Ensure alignment */

    /* Walk the free list for a first-fit block */
    block_header_t *current = free_list;
    while (current != NULL) {
        if (current->is_free && current->size >= size) {
            current->is_free = false;
            return (void *)((uint32_t)current + HEADER_SIZE);
        }
        current = current->next;
    }

    /* No suitable block found — expand the heap */
    block_header_t *new_block = expand_heap(size);
    if (new_block == NULL) {
        return NULL;  /* Out of memory */
    }

    new_block->is_free = false;
    return (void *)((uint32_t)new_block + HEADER_SIZE);
}

/*
 * kfree — Free a previously allocated block
 *
 * Simply marks the block as free. No coalescing is performed.
 *
 * @param ptr  Pointer to the memory to free (must have been returned by kmalloc)
 */
void kfree(void *ptr) {
    if (ptr == NULL) return;

    /* Walk back to the header */
    block_header_t *block = (block_header_t *)((uint32_t)ptr - HEADER_SIZE);
    block->is_free = true;
}
