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

/*
 * kernel_main — Primary kernel initialization routine
 *
 * @param magic    Multiboot magic number (should be 0x2BADB002)
 * @param mboot    Pointer to Multiboot information structure
 */
void kernel_main(uint32_t magic, uint32_t *mboot) {
    /* Suppress unused parameter warnings until we use these */
    (void)magic;
    (void)mboot;

    /* ---- Stage 1: VGA Text Driver ---- */
    vga_init();

    /* ---- Stage 2: Global Descriptor Table ---- */
    gdt_init();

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
    vga_print("  SnakeOS v0.1 — x86 Hobby Kernel\n");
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
    vga_print("  [INFO] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_printf("Multiboot magic: %x\n", magic);

    vga_print("\n");
    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_print("  Hello, SnakeOS!\n\n");

    vga_set_color(VGA_DARK_GREY, VGA_BLACK);
    vga_print("  System halted. Waiting for further initialization...\n");

    /* ---- Idle loop ---- */
    for (;;) {
        __asm__ volatile("hlt");
    }
}
