#include <stdint.h>
#include "print.h"

volatile uint32_t ticks = 0;
volatile int need_resched = 0;

void irq0_handler() {
    ticks++;
    need_resched = 1;

    outb(0x20, 0x20);
}
