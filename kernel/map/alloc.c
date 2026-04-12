#include <stdint.h>
#include "map.h"

static uint32_t heap_ptr = 0;

void init_heap() {
    heap_ptr = find_avaliable();
}

void* kmalloc(uint32_t size) {
    void* addr = (void*)heap_ptr;
    heap_ptr += size;
    return addr;
}

void* kmalloc_page_aligned(uint32_t pages) {
    if (heap_ptr & 0xFFF)
        heap_ptr = (heap_ptr + 0xFFF) & ~0xFFF;
    void* addr = (void*)heap_ptr;
    heap_ptr += pages * 0x1000;
    kprintf("Addr: 0x%lx\n", addr);
    return addr;
}
