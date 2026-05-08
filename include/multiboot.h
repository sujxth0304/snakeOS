#ifndef SNAKEOS_MULTIBOOT_H
#define SNAKEOS_MULTIBOOT_H

#include "types.h"

/*
 * SnakeOS — Multiboot Information Structures
 *
 * When GRUB loads our kernel, it passes a pointer to a multiboot_info_t
 * structure containing details about the machine: available memory,
 * memory map, boot device, etc.
 *
 * We primarily use the memory map (mmap) to discover which physical
 * memory regions are usable for our PMM.
 *
 * Reference: Multiboot Specification v0.6.96
 * https://www.gnu.org/software/grub/manual/multiboot/multiboot.html
 */

/* Multiboot magic values */
#define MULTIBOOT_BOOTLOADER_MAGIC  0x2BADB002

/* Flags in multiboot_info_t.flags */
#define MULTIBOOT_FLAG_MEM      (1 << 0)    /* mem_lower/mem_upper valid */
#define MULTIBOOT_FLAG_MMAP     (1 << 6)    /* mmap_length/mmap_addr valid */

/*
 * Multiboot information structure — passed by GRUB in EBX
 *
 * Only the fields we use are fully documented. The full spec defines
 * additional fields for boot device, command line, modules, etc.
 */
typedef struct __attribute__((packed)) {
    uint32_t flags;             /* Which fields are valid */

    /* Available memory (flag bit 0) */
    uint32_t mem_lower;         /* KB of lower memory (below 1MB) */
    uint32_t mem_upper;         /* KB of upper memory (above 1MB) */

    /* Boot device (flag bit 1) */
    uint32_t boot_device;

    /* Command line (flag bit 2) */
    uint32_t cmdline;

    /* Modules (flag bit 3) */
    uint32_t mods_count;
    uint32_t mods_addr;

    /* Symbol table / ELF section headers (flag bits 4-5) */
    uint32_t syms[4];

    /* Memory map (flag bit 6) — THIS IS WHAT WE NEED FOR PMM */
    uint32_t mmap_length;       /* Total size of memory map buffer */
    uint32_t mmap_addr;         /* Physical address of memory map */

    /* Additional fields we don't use yet */
    uint32_t drives_length;
    uint32_t drives_addr;
    uint32_t config_table;
    uint32_t boot_loader_name;
    uint32_t apm_table;
} multiboot_info_t;

/*
 * Memory map entry — one per memory region
 *
 * GRUB provides an array of these. The 'size' field is at offset -4
 * from the start of each entry (it gives the size of the rest of
 * the structure, excluding itself).
 *
 * Type values:
 *   1 = Available (usable RAM)
 *   2 = Reserved
 *   3 = ACPI reclaimable
 *   4 = ACPI NVS
 *   5 = Bad memory
 */
#define MULTIBOOT_MMAP_TYPE_AVAILABLE   1
#define MULTIBOOT_MMAP_TYPE_RESERVED    2

typedef struct __attribute__((packed)) {
    uint32_t size;              /* Size of this entry (excluding this field) */
    uint64_t base_addr;         /* Physical start address of region */
    uint64_t length;            /* Length of region in bytes */
    uint32_t type;              /* Memory type (1 = available) */
} multiboot_mmap_entry_t;

#endif /* SNAKEOS_MULTIBOOT_H */
