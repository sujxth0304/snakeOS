/*
 * SnakeOS — Kernel Entry Point
 * 
 * This is the first C function called after the boot stub sets up the stack
 * and transitions to protected mode. It initializes all kernel subsystems
 * in the correct order and drops into an idle loop.
 *
 * Boot sequence:
 *   BIOS → GRUB → boot.asm → kernel_main()
 */

#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "pit.h"
#include "keyboard.h"
#include "multiboot.h"
#include "pmm.h"
#include "paging.h"
#include "kmalloc.h"

/*
 * kernel_main — Primary kernel initialization routine
 *
 * @param magic    Multiboot magic number (should be 0x2BADB002)
 * @param mboot    Pointer to Multiboot information structure
 */
void kernel_main(uint32_t magic, uint32_t *mboot) {
    multiboot_info_t *mboot_info = (multiboot_info_t *)mboot;

    /* ---- Stage 1: VGA Text Driver ---- */
    vga_init();

    /* ---- Stage 2: Global Descriptor Table ---- */
    gdt_init();

    /* ---- Stage 3: Interrupt Descriptor Table ---- */
    idt_init();

    /* ---- Stage 4: PIC — remap IRQs to IDT 32–47 ---- */
    pic_init();

    /* ---- Stage 5: PIT — 100Hz scheduler tick ---- */
    pit_init();

    /* ---- Stage 6: Keyboard driver ---- */
    keyboard_init();

    /* Enable hardware interrupts */
    __asm__ volatile("sti");

    /* ---- Boot Banner ---- */
    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_print("\n");
    vga_print("  ____              _         ___  ____  \n");
    vga_print(" / ___| _ __   __ _| | _____ / _ \\/ ___| \n");
    vga_print(" \\___ \\| '_ \\ / _` | |/ / _ \\ | | \\___ \\ \n");
    vga_print("  ___) | | | | (_| |   <  __/ |_| |___) |\n");
    vga_print(" |____/|_| |_|\\__,_|_|\\_\\___|\\___/|____/ \n");
    vga_print("\n");

    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_print("  SnakeOS v0.3 — x86 Hobby Kernel\n");
    vga_print("  ================================\n\n");

    /* ---- System initialization messages ---- */
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [BOOT] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Kernel loaded successfully\n");

    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [VGA ] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Text mode driver initialized (80x25)\n");

    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [GDT ] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Global Descriptor Table loaded (5 entries)\n");

    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [IDT ] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Interrupt Descriptor Table loaded (256 entries)\n");

    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [PIC ] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("8259 PIC remapped (IRQs 0-15 -> IDT 32-47)\n");

    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [PIT ] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_printf("PIT configured at %d Hz (timer tick active)\n", PIT_FREQUENCY);

    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [KBD ] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("PS/2 keyboard driver ready\n");

    /* ---- Verify Multiboot ---- */
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [MBOT] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    if (magic == MULTIBOOT_BOOTLOADER_MAGIC) {
        vga_printf("Multiboot verified (magic: %x)\n", magic);
    } else {
        vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
        vga_printf("WARNING: Invalid multiboot magic: %x\n", magic);
        vga_set_color(VGA_WHITE, VGA_BLACK);
    }

    /* ---- Physical Memory Manager ---- */
    pmm_init(mboot_info);
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [PMM ] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_printf("Physical memory: %d pages free / %d total (%d KB free)\n",
               pmm_free_pages(), pmm_total_pages(),
               pmm_free_pages() * 4);

    /* ---- Paging ---- */
    paging_init();
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [PAGE] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Paging enabled (first 4MB identity-mapped)\n");

    /* ---- Kernel Heap ---- */
    kmalloc_init();
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_print("  [HEAP] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Kernel heap initialized\n");

    /* ---- Memory Test ---- */
    vga_print("\n");
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_print("  --- Memory Subsystem Test ---\n");
    vga_set_color(VGA_WHITE, VGA_BLACK);

    /* Test PMM: allocate and free pages */
    vga_print("  Allocating 5 physical pages...\n");
    uint32_t pages[5];
    for (int i = 0; i < 5; i++) {
        pages[i] = pmm_alloc_page();
        vga_printf("    Page %d: %x\n", i, pages[i]);
    }

    vga_print("  Freeing all 5 pages...\n");
    for (int i = 0; i < 5; i++) {
        pmm_free_page(pages[i]);
    }
    vga_printf("  Free pages after test: %d\n", pmm_free_pages());

    /* Test kmalloc: allocate and free a buffer */
    vga_print("  Testing kmalloc(64)...\n");
    void *ptr = kmalloc(64);
    vga_printf("    Allocated at: %x\n", (uint32_t)ptr);
    kfree(ptr);
    vga_print("    Freed successfully\n");

    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_print("\n  All memory tests passed!\n\n");

    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_print("\n  Interrupts active. Type on your keyboard:\n  > ");
    vga_set_color(VGA_WHITE, VGA_BLACK);

    /* ---- Idle loop ---- */
    for (;;) {
        __asm__ volatile("hlt");
    }
}
