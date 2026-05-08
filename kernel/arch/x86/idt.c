/*
 * SnakeOS — Interrupt Descriptor Table (IDT) Implementation
 *
 * Sets up 256 interrupt gates:
 *   0–31:   CPU exceptions (ISRs)
 *   32–47:  Hardware IRQs (remapped via PIC)
 *   128:    System call gate (int 0x80)
 *
 * Each ISR/IRQ has an assembly stub (in isr.asm) that saves registers,
 * pushes the interrupt number, and calls isr_handler() / irq_handler().
 * The C handler dispatches to registered callbacks.
 */

#include "idt.h"
#include "vga.h"

/* ---------- IDT storage ---------- */
static idt_entry_t idt[IDT_ENTRIES];
static idt_ptr_t   idt_pointer;

/* Handler function pointers — one per interrupt */
static interrupt_handler_t handlers[IDT_ENTRIES];

/* ---------- ISR stubs (defined in isr.asm) ---------- */

/* CPU exceptions (ISRs 0–31) */
extern void isr0(void);  extern void isr1(void);  extern void isr2(void);
extern void isr3(void);  extern void isr4(void);  extern void isr5(void);
extern void isr6(void);  extern void isr7(void);  extern void isr8(void);
extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void);
extern void isr15(void); extern void isr16(void); extern void isr17(void);
extern void isr18(void); extern void isr19(void); extern void isr20(void);
extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void);
extern void isr27(void); extern void isr28(void); extern void isr29(void);
extern void isr30(void); extern void isr31(void);

/* Hardware IRQs (32–47) */
extern void irq0(void);  extern void irq1(void);  extern void irq2(void);
extern void irq3(void);  extern void irq4(void);  extern void irq5(void);
extern void irq6(void);  extern void irq7(void);  extern void irq8(void);
extern void irq9(void);  extern void irq10(void); extern void irq11(void);
extern void irq12(void); extern void irq13(void); extern void irq14(void);
extern void irq15(void);

/* System call (128) */
extern void isr128(void);

/* ---------- Exception names (for panic messages) ---------- */
static const char *exception_names[] = {
    "Division By Zero",           "Debug",
    "Non-Maskable Interrupt",     "Breakpoint",
    "Overflow",                   "Bound Range Exceeded",
    "Invalid Opcode",             "Device Not Available",
    "Double Fault",               "Coprocessor Segment Overrun",
    "Invalid TSS",                "Segment Not Present",
    "Stack-Segment Fault",        "General Protection Fault",
    "Page Fault",                 "Reserved",
    "x87 FPU Error",              "Alignment Check",
    "Machine Check",              "SIMD FPU Exception",
    "Virtualization Exception",   "Control Protection Exception",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved",
    "Hypervisor Injection",       "VMM Communication Exception",
    "Security Exception",         "Reserved"
};

/* ---------- Public API ---------- */

/*
 * idt_set_gate — Set a single IDT entry
 */
void idt_set_gate(uint8_t num, uint32_t handler, uint16_t selector, uint8_t type_attr) {
    idt[num].offset_low  = (uint16_t)(handler & 0xFFFF);
    idt[num].offset_high = (uint16_t)((handler >> 16) & 0xFFFF);
    idt[num].selector    = selector;
    idt[num].zero        = 0;
    idt[num].type_attr   = type_attr;
}

/*
 * register_interrupt_handler — Register a C callback for an interrupt
 */
void register_interrupt_handler(uint8_t n, interrupt_handler_t handler) {
    handlers[n] = handler;
}

/*
 * idt_init — Initialize the IDT with all ISR and IRQ gates
 */
void idt_init(void) {
    idt_pointer.limit = (sizeof(idt_entry_t) * IDT_ENTRIES) - 1;
    idt_pointer.base  = (uint32_t)&idt;

    /* Zero out all entries and handlers */
    for (int i = 0; i < IDT_ENTRIES; i++) {
        idt_set_gate(i, 0, 0, 0);
        handlers[i] = 0;
    }

    /* Install CPU exception handlers (ISR 0–31) */
    idt_set_gate(0,  (uint32_t)isr0,  0x08, IDT_GATE_INT32);
    idt_set_gate(1,  (uint32_t)isr1,  0x08, IDT_GATE_INT32);
    idt_set_gate(2,  (uint32_t)isr2,  0x08, IDT_GATE_INT32);
    idt_set_gate(3,  (uint32_t)isr3,  0x08, IDT_GATE_INT32);
    idt_set_gate(4,  (uint32_t)isr4,  0x08, IDT_GATE_INT32);
    idt_set_gate(5,  (uint32_t)isr5,  0x08, IDT_GATE_INT32);
    idt_set_gate(6,  (uint32_t)isr6,  0x08, IDT_GATE_INT32);
    idt_set_gate(7,  (uint32_t)isr7,  0x08, IDT_GATE_INT32);
    idt_set_gate(8,  (uint32_t)isr8,  0x08, IDT_GATE_INT32);
    idt_set_gate(9,  (uint32_t)isr9,  0x08, IDT_GATE_INT32);
    idt_set_gate(10, (uint32_t)isr10, 0x08, IDT_GATE_INT32);
    idt_set_gate(11, (uint32_t)isr11, 0x08, IDT_GATE_INT32);
    idt_set_gate(12, (uint32_t)isr12, 0x08, IDT_GATE_INT32);
    idt_set_gate(13, (uint32_t)isr13, 0x08, IDT_GATE_INT32);
    idt_set_gate(14, (uint32_t)isr14, 0x08, IDT_GATE_INT32);
    idt_set_gate(15, (uint32_t)isr15, 0x08, IDT_GATE_INT32);
    idt_set_gate(16, (uint32_t)isr16, 0x08, IDT_GATE_INT32);
    idt_set_gate(17, (uint32_t)isr17, 0x08, IDT_GATE_INT32);
    idt_set_gate(18, (uint32_t)isr18, 0x08, IDT_GATE_INT32);
    idt_set_gate(19, (uint32_t)isr19, 0x08, IDT_GATE_INT32);
    idt_set_gate(20, (uint32_t)isr20, 0x08, IDT_GATE_INT32);
    idt_set_gate(21, (uint32_t)isr21, 0x08, IDT_GATE_INT32);
    idt_set_gate(22, (uint32_t)isr22, 0x08, IDT_GATE_INT32);
    idt_set_gate(23, (uint32_t)isr23, 0x08, IDT_GATE_INT32);
    idt_set_gate(24, (uint32_t)isr24, 0x08, IDT_GATE_INT32);
    idt_set_gate(25, (uint32_t)isr25, 0x08, IDT_GATE_INT32);
    idt_set_gate(26, (uint32_t)isr26, 0x08, IDT_GATE_INT32);
    idt_set_gate(27, (uint32_t)isr27, 0x08, IDT_GATE_INT32);
    idt_set_gate(28, (uint32_t)isr28, 0x08, IDT_GATE_INT32);
    idt_set_gate(29, (uint32_t)isr29, 0x08, IDT_GATE_INT32);
    idt_set_gate(30, (uint32_t)isr30, 0x08, IDT_GATE_INT32);
    idt_set_gate(31, (uint32_t)isr31, 0x08, IDT_GATE_INT32);

    /* Install hardware IRQ handlers (IRQ 0–15 → IDT 32–47) */
    idt_set_gate(32, (uint32_t)irq0,  0x08, IDT_GATE_INT32);
    idt_set_gate(33, (uint32_t)irq1,  0x08, IDT_GATE_INT32);
    idt_set_gate(34, (uint32_t)irq2,  0x08, IDT_GATE_INT32);
    idt_set_gate(35, (uint32_t)irq3,  0x08, IDT_GATE_INT32);
    idt_set_gate(36, (uint32_t)irq4,  0x08, IDT_GATE_INT32);
    idt_set_gate(37, (uint32_t)irq5,  0x08, IDT_GATE_INT32);
    idt_set_gate(38, (uint32_t)irq6,  0x08, IDT_GATE_INT32);
    idt_set_gate(39, (uint32_t)irq7,  0x08, IDT_GATE_INT32);
    idt_set_gate(40, (uint32_t)irq8,  0x08, IDT_GATE_INT32);
    idt_set_gate(41, (uint32_t)irq9,  0x08, IDT_GATE_INT32);
    idt_set_gate(42, (uint32_t)irq10, 0x08, IDT_GATE_INT32);
    idt_set_gate(43, (uint32_t)irq11, 0x08, IDT_GATE_INT32);
    idt_set_gate(44, (uint32_t)irq12, 0x08, IDT_GATE_INT32);
    idt_set_gate(45, (uint32_t)irq13, 0x08, IDT_GATE_INT32);
    idt_set_gate(46, (uint32_t)irq14, 0x08, IDT_GATE_INT32);
    idt_set_gate(47, (uint32_t)irq15, 0x08, IDT_GATE_INT32);

    /* Install system call handler (int 0x80) — DPL=3 so user mode can invoke */
    idt_set_gate(128, (uint32_t)isr128, 0x08, IDT_GATE_USER);

    /* Load the IDT */
    idt_flush((uint32_t)&idt_pointer);
}

/*
 * isr_handler — C handler for CPU exceptions (ISR 0–31)
 *
 * Called from the assembly ISR stubs after registers are saved.
 * Dispatches to registered handler or prints a panic message.
 */
void isr_handler(registers_t *regs) {
    if (handlers[regs->int_no]) {
        handlers[regs->int_no](regs);
        return;
    }

    /* Unhandled exception — kernel panic */
    vga_set_color(VGA_WHITE, VGA_RED);
    vga_print("\n\n  *** KERNEL PANIC ***\n");
    vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
    vga_printf("  Exception: %s (INT %d)\n",
               regs->int_no < 32 ? exception_names[regs->int_no] : "Unknown",
               regs->int_no);
    vga_printf("  Error code: %x\n", regs->err_code);
    vga_printf("  EIP: %x  CS: %x  EFLAGS: %x\n", regs->eip, regs->cs, regs->eflags);
    vga_printf("  EAX: %x  EBX: %x  ECX: %x  EDX: %x\n",
               regs->eax, regs->ebx, regs->ecx, regs->edx);

    /* Halt forever */
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

/*
 * irq_handler — C handler for hardware IRQs (IDT 32–47)
 *
 * Called from the assembly IRQ stubs. After dispatching, sends
 * End-of-Interrupt (EOI) to the PIC(s).
 */
void irq_handler(registers_t *regs) {
    /* Dispatch to registered handler */
    if (handlers[regs->int_no]) {
        handlers[regs->int_no](regs);
    }

    /* Send End-of-Interrupt to PIC(s)
     * If IRQ came from slave PIC (IRQ 8–15 → IDT 40–47), send EOI to both */
    if (regs->int_no >= 40) {
        /* EOI to slave PIC (port 0xA0) */
        __asm__ volatile("outb %0, %1" : : "a"((uint8_t)0x20), "Nd"((uint16_t)0xA0));
    }
    /* EOI to master PIC (port 0x20) */
    __asm__ volatile("outb %0, %1" : : "a"((uint8_t)0x20), "Nd"((uint16_t)0x20));
}
