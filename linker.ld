/*
 * SnakeOS — Kernel Linker Script
 *
 * Places the kernel at virtual address 0xC0000000 (higher-half design).
 * GRUB loads the ELF at the physical address (VA - 0xC0000000).
 * The AT() directive tells the linker the load address differs from the
 * link address — essential for higher-half kernel paging setup.
 *
 * For Week 1-2 (pre-paging), we use a simplified version that identity-maps.
 * This will be updated in Week 3 when paging is enabled.
 */

ENTRY(boot_start)

SECTIONS
{
    /* Start at 1MB — standard kernel load address above BIOS/real-mode area */
    . = 1M;

    /* Export kernel start address for the PMM */
    __kernel_start = .;

    /* Code section */
    .text ALIGN(4K) :
    {
        *(.multiboot)       /* Multiboot header must be early in the binary */
        *(.text)
    }

    /* Read-only data */
    .rodata ALIGN(4K) :
    {
        *(.rodata)
    }

    /* Initialized data */
    .data ALIGN(4K) :
    {
        *(.data)
    }

    /* Uninitialized data (BSS) — zeroed by bootloader */
    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss)
    }

    /* Export kernel end address for the PMM */
    __kernel_end = .;
}
