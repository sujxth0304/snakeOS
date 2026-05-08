; =============================================================================
; SnakeOS — Multiboot Boot Stub
; =============================================================================
; This file sets up the Multiboot header for GRUB, enters 32-bit protected
; mode, creates an initial stack, and jumps to the C kernel entry point.
;
; The Multiboot specification requires a magic number (0x1BADB002) in the
; first 8KB of the kernel image so the bootloader can identify it.
; =============================================================================

; Multiboot constants
MBOOT_MAGIC     equ 0x1BADB002          ; Multiboot magic number
MBOOT_FLAGS     equ 0x00000003          ; Flags: align modules, provide meminfo
MBOOT_CHECKSUM  equ -(MBOOT_MAGIC + MBOOT_FLAGS)  ; Must sum to zero

; Stack size: 16 KB
STACK_SIZE      equ 16384

; =============================================================================
; Multiboot Header — must be in the first 8KB of the kernel binary
; =============================================================================
section .multiboot
align 4
    dd MBOOT_MAGIC
    dd MBOOT_FLAGS
    dd MBOOT_CHECKSUM

; =============================================================================
; BSS Section — Kernel stack
; =============================================================================
section .bss
align 16
stack_bottom:
    resb STACK_SIZE
stack_top:

; =============================================================================
; Text Section — Entry point
; =============================================================================
section .text
global boot_start
extern kernel_main

boot_start:
    ; Set up the kernel stack
    mov esp, stack_top

    ; Push the Multiboot info pointer (ebx) and magic number (eax)
    ; These are passed by GRUB to us in registers
    push ebx                ; Multiboot info structure pointer
    push eax                ; Multiboot magic number (should be 0x2BADB002)

    ; Call the C kernel entry point
    call kernel_main

    ; If kernel_main returns (it shouldn't), halt the CPU
.hang:
    cli                     ; Disable interrupts
    hlt                     ; Halt the processor
    jmp .hang               ; Loop forever (in case of NMI)
