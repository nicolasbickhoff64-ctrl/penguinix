#ifndef IDT_H
#define IDT_H

#include <stdint.h>

struct idt_entry {
    uint16_t base_low;    // bits 0-15 do handler
    uint16_t sel;         // segment selector (ex: kernel CS)
    uint8_t  zero;        // sempre 0
    uint8_t  flags;       // tipo e DPL
    uint16_t base_high;   // bits 16-31 do handler
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

#endif
