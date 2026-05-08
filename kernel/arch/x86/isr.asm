; =============================================================================
; SnakeOS — ISR and IRQ Assembly Stubs
; =============================================================================
; These stubs are called by the CPU when an interrupt fires. They:
;   1. Push a dummy error code (if the CPU didn't push one)
;   2. Push the interrupt number
;   3. Save all general-purpose registers (pusha)
;   4. Call the C handler (isr_handler or irq_handler)
;   5. Restore registers and return with iret
;
; The CPU automatically pushes: SS, ESP, EFLAGS, CS, EIP (and error code
; for some exceptions). Our stubs add the rest to create a complete
; registers_t struct on the stack.
; =============================================================================

; ---- IDT flush (load the IDT register) ----
section .text
global idt_flush
idt_flush:
    mov eax, [esp + 4]
    lidt [eax]
    ret

; =============================================================================
; ISR Common Stub — called by all ISR entry points
; =============================================================================
extern isr_handler

isr_common_stub:
    pusha                   ; Push edi, esi, ebp, esp, ebx, edx, ecx, eax

    ; Save the data segment
    mov ax, ds
    push eax

    ; Load kernel data segment
    mov ax, 0x10            ; Kernel data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Pass pointer to the register struct (it's on the stack)
    push esp
    call isr_handler
    add esp, 4              ; Clean up the pushed parameter

    ; Restore data segment
    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa                    ; Restore edi, esi, ebp, esp, ebx, edx, ecx, eax
    add esp, 8              ; Clean up error code and interrupt number
    iret                    ; Return from interrupt

; =============================================================================
; IRQ Common Stub — called by all IRQ entry points
; =============================================================================
extern irq_handler

irq_common_stub:
    pusha

    mov ax, ds
    push eax

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp
    call irq_handler
    add esp, 4

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa
    add esp, 8
    iret

; =============================================================================
; ISR Entry Points (CPU Exceptions 0–31)
; =============================================================================
; Some exceptions push an error code automatically (8, 10–14, 17, 21, 29, 30).
; For the rest, we push a dummy 0 to keep the stack layout consistent.
; =============================================================================

%macro ISR_NOERR 1
global isr%1
isr%1:
    push dword 0            ; Dummy error code
    push dword %1           ; Interrupt number
    jmp isr_common_stub
%endmacro

%macro ISR_ERR 1
global isr%1
isr%1:
    ; CPU already pushed the error code
    push dword %1           ; Interrupt number
    jmp isr_common_stub
%endmacro

; Exceptions that DO NOT push error codes
ISR_NOERR 0    ; Division By Zero
ISR_NOERR 1    ; Debug
ISR_NOERR 2    ; Non-Maskable Interrupt
ISR_NOERR 3    ; Breakpoint
ISR_NOERR 4    ; Overflow
ISR_NOERR 5    ; Bound Range Exceeded
ISR_NOERR 6    ; Invalid Opcode
ISR_NOERR 7    ; Device Not Available
ISR_ERR   8    ; Double Fault (has error code)
ISR_NOERR 9    ; Coprocessor Segment Overrun
ISR_ERR   10   ; Invalid TSS (has error code)
ISR_ERR   11   ; Segment Not Present (has error code)
ISR_ERR   12   ; Stack-Segment Fault (has error code)
ISR_ERR   13   ; General Protection Fault (has error code)
ISR_ERR   14   ; Page Fault (has error code)
ISR_NOERR 15   ; Reserved
ISR_NOERR 16   ; x87 FPU Error
ISR_ERR   17   ; Alignment Check (has error code)
ISR_NOERR 18   ; Machine Check
ISR_NOERR 19   ; SIMD FPU Exception
ISR_NOERR 20   ; Virtualization Exception
ISR_ERR   21   ; Control Protection Exception (has error code)
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERR   29   ; VMM Communication Exception (has error code)
ISR_ERR   30   ; Security Exception (has error code)
ISR_NOERR 31

; System call (int 0x80 = 128)
ISR_NOERR 128

; =============================================================================
; IRQ Entry Points (Hardware Interrupts 0–15 → IDT 32–47)
; =============================================================================

%macro IRQ 2
global irq%1
irq%1:
    push dword 0            ; Dummy error code
    push dword %2           ; IDT entry number (IRQ + 32)
    jmp irq_common_stub
%endmacro

IRQ  0, 32     ; PIT Timer
IRQ  1, 33     ; Keyboard
IRQ  2, 34     ; Cascade (PIC2 → PIC1)
IRQ  3, 35     ; COM2
IRQ  4, 36     ; COM1
IRQ  5, 37     ; LPT2
IRQ  6, 38     ; Floppy Disk
IRQ  7, 39     ; LPT1 / Spurious
IRQ  8, 40     ; CMOS RTC
IRQ  9, 41     ; Free
IRQ 10, 42     ; Free
IRQ 11, 43     ; Free
IRQ 12, 44     ; PS/2 Mouse
IRQ 13, 45     ; FPU
IRQ 14, 46     ; Primary ATA
IRQ 15, 47     ; Secondary ATA
