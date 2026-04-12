#include <stdint.h>
#include "map.h"
#include <stddef.h>
#include "print.h"

#define MAX_PAGES 16384
#define MAP_FAILED (void*)-1;

static int default_base = 0x7f000000;
static int default_user_base = 0x7f000000;

struct pages free_pages[MAX_PAGES] = {0};
int free_page_count = 0;

struct vma kernel_mmap[MAX_PAGES] = {0};
int vma_count = 0;

struct vma user_mmap[MAX_PAGES] = {0};
int vma_user_count = 0;

uint32_t page_directory[1024] __attribute__((aligned(4096)));
uint32_t first_page_table[1024] __attribute__((aligned(4096)));

page_entry_t page_map[MAX_KERNEL_PAGES] = {0};

int find_vma(uintptr_t addr) {
    for (int i = 0; i < vma_count; i++) {
        struct vma *v = &kernel_mmap[i];
        if (addr >= v->addr && addr < v->addr + v->len) {
            return 1;
        }
    }
    return 0;
}

int find_user_vma(uintptr_t addr) {
    for (int i = 0; i < vma_user_count; i++) {
        struct vma *v = &user_mmap[i];
        if (addr >= v->addr && addr < v->addr + v->len) {
            return 1;
        }
    }
    return 0;
}

struct vma *find_vma_pointer(uintptr_t addr) {
    for (int i = 0; i < vma_count; i++) {
        struct vma *v = &kernel_mmap[i];
        if (addr >= v->addr && addr < v->addr + v->len) {
            return v;
        }
    }
    return NULL;
}

struct vma *find_user_vma_pointer(uintptr_t addr) {
    for (int i = 0; i < vma_user_count; i++) {
        struct vma *v = &user_mmap[i];
        if (addr >= v->addr && addr < v->addr + v->len) {
            return v;
        }
    }
    return NULL;
}

int add_vma(void *addr, size_t length, int prot) {
    struct vma *v = &kernel_mmap[vma_count++];
    v->addr = (uint32_t)addr;
    v->len = length;
    v->prot = prot;
    return 0;
}

int add_user_vma(void *addr, size_t length, int prot) {
    struct vma *v = &user_mmap[vma_user_count++];
    v->addr = (uint32_t)addr;
    v->len = length;
    v->prot = prot;
    return 0;
}

uintptr_t find_avaliable() {
    for (int i = 0; i < free_page_count; i++) {
        if (free_pages[i].status == AVALIABLE) { return (uintptr_t)free_pages[i].paddr; }
    }
    return NULL;
}

uint32_t second_page_table[1024];

void paging_init() {
    // zera tudo
    for (int i = 0; i < 1024; i++) {
        page_directory[i] = 0;
    }

    // identity mapping 0 → 4MB
    for (int i = 0; i < 1024; i++) {
        first_page_table[i] =
            (i * 0x1000) | PAGE_PRESENT | PAGE_WRITE;
    }

    for (int i = 0; (i+1024) < 2048; i++) {
         second_page_table[i] = ((i+1024) * 0x1000) | PAGE_PRESENT | PAGE_WRITE;
    }

    // conecta PT ao PD
    page_directory[0] =
        ((uint32_t)first_page_table) | PAGE_PRESENT | PAGE_WRITE;
    page_directory[1] = ((uint32_t)second_page_table) | PAGE_PRESENT | PAGE_WRITE;
    first_page_table[0] = 0;
    uint32_t fb_start = framebuffer & ~0xFFF;
uint32_t fb_end   = (framebuffer + framebuffer_height * framebuffer_pitch + 0xFFF) & ~0xFFF;

for (uint32_t addr = fb_start; addr < fb_end; addr += 0x1000) {
    uint32_t pd_index = addr >> 22;
    uint32_t pt_index = (addr >> 12) & 0x3FF;
    uint32_t *pt;

    // cria uma nova page table se não existir
    if (!(page_directory[pd_index] & PAGE_PRESENT)) {
        pt = (uint32_t*)kmalloc_page_aligned(1);  // só para page table
        for (int i = 0; i < 1024; i++) pt[i] = 0;
        page_directory[pd_index] = ((uint32_t)pt) | PAGE_PRESENT | PAGE_WRITE;
    } else {
        pt = (uint32_t*)(page_directory[pd_index] & 0xFFFFF000);
    }

    // mapeia **a página física do framebuffer** (não kmalloc!)
    pt[pt_index] = (addr & 0xFFFFF000) | PAGE_PRESENT | PAGE_WRITE;
}
}

void kernel_map(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags) {
    uint32_t pd_index = virt_addr >> 22;
    uint32_t pt_index = (virt_addr >> 12) & 0x3FF;
    uint32_t *pt;

    if (!(page_directory[pd_index] & PAGE_PRESENT)) {
        pt = (uint32_t*)kmalloc_page_aligned(1);
        for (int i = 0; i < 1024; i++) pt[i] = 0;
        page_directory[pd_index] = ((uint32_t)pt) | PAGE_PRESENT | PAGE_WRITE;
    } else {
        pt = (uint32_t*)(page_directory[pd_index] & 0xFFFFF000);
    }

    pt[pt_index] = (phys_addr & 0xFFFFF000) | (flags & 0xFFF) | PAGE_PRESENT;
}

#define TEMP_MAP 0xC1400000

void generic_map(uint32_t virt, uint32_t phys, uint32_t flags, uint32_t *pd) {

    uint32_t pd_index = virt >> 22;
    uint32_t pt_index = (virt >> 12) & 0x3FF;

    uint32_t *pt;

    if (!(pd[pd_index] & PAGE_PRESENT)) {
        uint32_t pt_phys = kmalloc_page_aligned(1);
        pt = (uint32_t*)pt_phys;
        memset(pt, 0, 4096);

        pd[pd_index] = pt_phys | PAGE_PRESENT | PAGE_WRITE | PAGE_USER;
    } else {
        pt = (uint32_t*)(pd[pd_index] & 0xFFFFF000);
    }

    pt[pt_index] = (phys & 0xFFFFF000) | flags | PAGE_PRESENT;
}

void *kmmap(void *addr, size_t length, int prot) {
    size_t len = (length + 0xFFF) & ~0xFFF; // alinhar 4KB

    if (vma_count >= MAX_PAGES) return MAP_FAILED;

    void *p;
    if (!addr) {
        p = (void*)default_base;
        default_base += len;
    } else {
        p = addr;
    }

    add_vma(p, len, prot);
    return p;
}

void *ummap(void *addr, size_t length, int prot) {
    size_t len = (length + 0xFFF) & ~0xFFF; // alinhar 4KB

    if (vma_count >= MAX_PAGES) return MAP_FAILED;

    void *p;
    if (!addr) {
        p = (void*)default_user_base;
        default_user_base += len;
    } else {
        p = addr;
    }

    add_user_vma(p, len, prot);
    return p;
}
