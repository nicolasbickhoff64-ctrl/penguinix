#include <stdint.h>
#include "idt.h"

#define IDT_ENTRIES 256

struct idt_entry idt[IDT_ENTRIES];
struct idt_ptr   idtp;

extern void isr_page_fault();
extern void irq1();
extern void irq0();
extern void isr_breakpoint();
extern void isr_general_fault();
extern void isr_double_fault();
extern void isr_syscall();

void idt_set_gate(int n, uint32_t handler, uint16_t sel, uint8_t flags) {
    idt[n].base_low  = handler & 0xFFFF;
    idt[n].base_high = (handler >> 16) & 0xFFFF;
    idt[n].sel       = sel;
    idt[n].zero      = 0;
    idt[n].flags     = flags;
}

void idt_init() {
    idtp.limit = sizeof(idt) - 1;
    idtp.base  = (uint32_t)&idt;

    // limpar IDT
    for (int i = 0; i < IDT_ENTRIES; i++)
        idt_set_gate(i, 0, 0, 0);

    idt_set_gate(14, (uint32_t)isr_page_fault, 0x08, 0x8E);
    idt_set_gate(0x21, (uint32_t)irq1, 0x08, 0x8E);
    idt_set_gate(3, (uint32_t)isr_breakpoint, 0x08, 0xEE);
    idt_set_gate(0x80, (uint32_t)isr_syscall, 0x08, 0xEF);
    idt_set_gate(13, (uint32_t)isr_general_fault, 0x08, 0x8E);
    idt_set_gate(8, (uint32_t)isr_double_fault, 0x08, 0x8E);
    idt_set_gate(0x20, (uint32_t)irq0, 0x08, 0x8E);

    // carregar IDT
    asm volatile("lidtl (%0)" :: "r" (&idtp));
}
