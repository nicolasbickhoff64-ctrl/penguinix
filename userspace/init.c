#include <stdint.h>
#include <string.h>

#include "map.h"
#include "elf.h"
#include "pid.h"
#include "print.h"

// segmentos user (GDT)
#define USER_CODE_SEG 0x18
#define USER_DATA_SEG 0x20
#define USER_CS (USER_CODE_SEG | 0x3)
#define USER_DS (USER_DATA_SEG | 0x3)

extern uint32_t page_directory[1024];

static uint8_t *elf_code;
uint32_t *user_pd;

extern struct segment_descriptor gdt_start[7];

// ========================================
// 🔥 LOAD ELF (CORRIGIDO)
// ========================================
int load_elf(uint8_t *elf, uint32_t *pd, uint32_t *entry_out) {

    Elf32_Ehdr *e = (Elf32_Ehdr*)elf;

    // validar ELF
    if (e->e_ident[0] != 0x7F || e->e_ident[1] != 'E' ||
        e->e_ident[2] != 'L'  || e->e_ident[3] != 'F') {
        print("ELF inválido\n");
        return -1;
    }

    Elf32_Phdr *p = (Elf32_Phdr*)(elf + e->e_phoff);
    int entry_mapped = 0;

    for (int i = 0; i < e->e_phnum; i++) {

        if (p[i].p_type != PT_LOAD)
            continue;

        uint32_t page_start = p[i].p_vaddr & ~0xFFF;
        uint32_t page_end   = (p[i].p_vaddr + p[i].p_memsz + 0xFFF) & ~0xFFF;

        // flags corretas
        uint32_t flags = PAGE_PRESENT | PAGE_USER;
        if (p[i].p_flags & PF_W)
            flags |= PAGE_WRITE;

        // verificar entry
        if (e->e_entry >= p[i].p_vaddr &&
            e->e_entry <  p[i].p_vaddr + p[i].p_memsz) {
            entry_mapped = 1;
        }

        for (uint32_t addr = page_start; addr < page_end; addr += 0x1000) {

    uint32_t phys = kmalloc_page_aligned(1);
    uint8_t *mem = (uint8_t*)phys;
    memset(mem, 0, 4096);

    // 🔥 cálculo CORRETO
    uint32_t file_off = p[i].p_offset + (addr - p[i].p_vaddr);

    uint32_t to_copy = 0;

    if (addr < p[i].p_vaddr + p[i].p_filesz) {

        uint32_t remain = (p[i].p_vaddr + p[i].p_filesz) - addr;

        if (remain >= 0x1000)
            to_copy = 0x1000;
        else
            to_copy = remain;
    }

    if (to_copy > 0) {
        memcpy(mem, elf + file_off, to_copy);
    }

    generic_map(addr, phys, flags, pd);
    kernel_map(addr, phys, flags);
}
    }

    if (!entry_mapped) {
        print("Entry não está em PT_LOAD\n");
        return -1;
    }

    *entry_out = e->e_entry;
    return 0;
}

// ========================================
// 🚀 INIT USERSPACE
// ========================================
int userspace_init() {

    // =========================
    // 1️⃣ carregar ELF
    // =========================
    fat32_init(0);

    elf_code = (uint8_t*)kmalloc_page_aligned(256);
    fat32_read_file_by_path("/bin/init", elf_code, 1024 * 1024);

    // =========================
    // 2️⃣ criar page directory
    // =========================
    uint32_t user_pd_phys = kmalloc_page_aligned(1);
    user_pd = (uint32_t*)user_pd_phys;

    memset(user_pd, 0, 4096);

    // copiar kernel (identity mapping)
    memcpy(user_pd, page_directory, 4096);

    // =========================
    // 3️⃣ carregar ELF
    // =========================
    uint32_t eip;

    if (load_elf(elf_code, user_pd, &eip) != 0) {
        print("Erro ao carregar ELF\n");
        return -1;
    }

    // =========================
    // 4️⃣ stack user
    // =========================
    uint32_t stack_top = 0x00A00000;

    uint32_t page = 0;

    page = kmalloc_page_aligned(1);

    generic_map(0x009FD000, page,
        PAGE_PRESENT | PAGE_WRITE | PAGE_USER, user_pd);

    kernel_map(0x009FD000, page,
        PAGE_PRESENT | PAGE_WRITE | PAGE_USER);

    page = kmalloc_page_aligned(1);

    generic_map(0x009FE000, page,
        PAGE_PRESENT | PAGE_WRITE | PAGE_USER, user_pd);

    kernel_map(0x009FE000, page,
        PAGE_PRESENT | PAGE_WRITE | PAGE_USER);

    page = kmalloc_page_aligned(1);

    generic_map(0x009FF000, page,
        PAGE_PRESENT | PAGE_WRITE | PAGE_USER, user_pd);

    kernel_map(0x009FF000, page,
        PAGE_PRESENT | PAGE_WRITE | PAGE_USER);

    page = kmalloc_page_aligned(1);

    generic_map(0x00A00000, page,
        PAGE_PRESENT | PAGE_WRITE | PAGE_USER, user_pd);

    kernel_map(0x00A00000, page,
        PAGE_PRESENT | PAGE_WRITE | PAGE_USER);

    uint8_t *sstack_top = (uint8_t*)0x009FD000 + 0x4000; // topo (16KB)
uint8_t *sp = sstack_top;

// alinhar a 16 bytes
sp = (uint8_t*)((uintptr_t)sp & ~0xF);

// --- copiar strings ---
sp -= strlen("/bin/init") + 1;
char *arg0 = (char*)sp;
memcpy(arg0, "/bin/init", strlen("/bin/init") + 1);

sp -= strlen("HOME=/") + 1;
char *env0 = (char*)sp;
memcpy(env0, "HOME=/", strlen("HOME=/") + 1);

sp -= strlen("TERM=linux") + 1;
char *env1 = (char*)sp;
memcpy(env1, "TERM=linux", strlen("TERM=linux") + 1);

// alinhar de novo
sp = (uint8_t*)((uintptr_t)sp & ~0xF);

// --- envp ---
sp -= sizeof(char*) * 3;
char **envp = (char**)sp;
envp[0] = env0;
envp[1] = env1;
envp[2] = NULL;

// --- argv ---
sp -= sizeof(char*) * 2;
char **argv = (char**)sp;
argv[0] = arg0;
argv[1] = NULL;

// --- argc ---
sp -= sizeof(int);
*(int*)sp = 1;

    uint32_t esp = sp;

    // =========================
    // 5️⃣ DEBUG ENTRY
    // =========================
    uint32_t pde = user_pd[eip >> 22];
    uint32_t *pt = (uint32_t*)(pde & 0xFFFFF000);
    uint32_t pte = pt[(eip >> 12) & 0x3FF];
    uint32_t ldt_base = (uint32_t)ldt;
    uint32_t ldt_limit = sizeof(ldt) - 1;

    gdt_start[6].limit_low    = ldt_limit & 0xFFFF;
    gdt_start[6].base_low     = ldt_base & 0xFFFF;
    gdt_start[6].base_middle  = (ldt_base >> 16) & 0xFF;
    gdt_start[6].access       = 0x82; // P=1, DPL=0, LDT type
    gdt_start[6].granularity  = ((ldt_limit >> 16) & 0x0F);
    gdt_start[6].base_high    = (ldt_base >> 24) & 0xFF;

    kprintf("ENTRY: %x\n", eip);
    kprintf("PDE: %x\n", pde);
    kprintf("PTE: %x\n", pte);

    if (!pte) {
        kprintf("ERRO: entry não mapeado!\n");
        return -1;
    }

    // =========================
    // 6️⃣ criar processo
    // =========================
    int pid = alloc_pid();
    init_process(pid, 0);

    kprintf("Starting pid %d\n", pid);

    // =========================
    // 7️⃣ entrar em usermode
    // =========================
    //uint16_t ldt_selector = 6*8;
    //__asm__ volatile("lldt %0" : : "r"(ldt_selector));
    asm volatile(
        "cli\n"
        "mov %0, %%cr3\n"

        "mov %1, %%ds\n"
        "mov %1, %%es\n"
        "mov %1, %%fs\n"
        "mov %1, %%gs\n"

        "push %1\n"        // SS
        "push %2\n"        // ESP
        "push $0x202\n"    // EFLAGS
        "push %3\n"        // CS
        "push %4\n"        // EIP

        "xor %%eax, %%eax\n"
        "xor %%ebx, %%ebx\n"
        "xor %%ecx, %%ecx\n"
        "xor %%edx, %%edx\n"
        "xor %%esi, %%esi\n"
        "xor %%edi, %%edi\n"
        "xor %%ebp, %%ebp\n"

        "iret\n"
        :
        : "r"(user_pd_phys),
          "r"(USER_DS),
          "r"(esp),
          "r"(USER_CS),
          "r"(eip)
        : "memory"
    );

    return 0;
}
