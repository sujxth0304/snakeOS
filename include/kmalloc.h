#ifndef SNAKEOS_KMALLOC_H
#define SNAKEOS_KMALLOC_H

#include "types.h"

/*
 * SnakeOS — Kernel Heap Allocator
 *
 * Simple linked-list free-list allocator for dynamic kernel memory.
 * Uses the PMM to get physical pages, then manages sub-page allocations.
 *
 * This is NOT a production-grade allocator (no coalescing, no slab cache).
 * It's sufficient for allocating PCBs, buffers, and small structures.
 *
 * Each allocation is prefixed with a header storing its size,
 * enabling kfree() to know how much to return to the free list.
 */

/* Initialize the kernel heap */
void kmalloc_init(void);

/* Allocate 'size' bytes of kernel memory */
void *kmalloc(size_t size);

/* Free a previously allocated block */
void kfree(void *ptr);

#endif /* SNAKEOS_KMALLOC_H */
