; =============================================================================
; SnakeOS — GDT Flush Routine
; =============================================================================
; After setting up the GDT in C, we need to load it with the LGDT instruction
; and then reload ALL segment registers. Simply loading the GDT doesn't change
; the cached segment descriptors — we must explicitly reload them.
;
; The code segment (CS) cannot be loaded with MOV; it requires a far jump.
; =============================================================================

section .text
global gdt_flush

; void gdt_flush(uint32_t gdt_ptr)
; Loads the GDT pointer and reloads all segment registers
gdt_flush:
    mov eax, [esp + 4]     ; Get the pointer to the GDT descriptor
    lgdt [eax]              ; Load the GDT

    ; Reload data segment registers with kernel data segment selector (0x10)
    mov ax, 0x10            ; Kernel data segment = GDT entry 2
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Reload CS with a far jump to kernel code segment (0x08)
    ; A far jump is the ONLY way to change CS in protected mode
    jmp 0x08:.flush_done

.flush_done:
    ret
