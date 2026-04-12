#ifndef MAP_H
#define MAP_H

#include <stdint.h>
#include <stddef.h>

#define PAGE_PRESENT 1
#define PAGE_WRITE   2
#define PAGE_USER    4

#define MAX_KERNEL_PAGES 1024 // 4 MB / 4 KB
#define MAX_PAGES 16384
#define MAX_FREE_PAGES MAX_PAGES
extern uintptr_t KERNEL_START;
extern uintptr_t KERNEL_END;

typedef struct {
    uint32_t virt_addr;
    uint32_t phys_addr;
    uint32_t flags;
    uint8_t  present;
} page_entry_t;

#define AVALIABLE 0
#define AVAILABLE AVALIABLE
#define USED 1
#define BAD 2

struct pages {
    uint32_t paddr;
    uint32_t size;
    uint32_t status;
};

struct vma {
    uint32_t addr;
    size_t len;
    int prot;
};

extern page_entry_t page_map[MAX_KERNEL_PAGES];
extern uint32_t page_directory[1024];
extern struct pages free_pages[MAX_PAGES];
extern int free_page_count;

uintptr_t find_avaliable();
int add_vma(void *addr, size_t length, int prot);
int find_vma(uintptr_t addr);
struct vma *find_vma_ponter(uintptr_t addr);
void paging_init();
void enable_paging(uint32_t *page_dir);
void kernel_map(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags);
void *kmmap(void *addr, size_t length, int prot);
void* kmalloc(uint32_t size);
void* kmalloc_page_aligned(uint32_t pages);
void init_heap();

#endif
