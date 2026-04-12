#include <stdint.h>
#include "map.h"
#include "print.h"
#include "idt.h"
#include "multiboot2.h"
#include "time.h"

// ======================
// Configurações
// ======================
#define FOUR_GB 0x100000000ULL

extern char last_c;
char buffer[8192] = {0};
#define BUFFER_SIZE 8192

uint32_t framebuffer        = 0;
uint32_t framebuffer_pitch  = 0;
uint32_t framebuffer_width  = 0;
uint32_t framebuffer_height = 0;
uint8_t  framebuffer_bpp    = 0;
uint8_t  framebuffer_type   = 0;

// Kernel ocupa 1 MB + 14 KB (exemplo)
uintptr_t KERNEL_START = 0x100000;
uintptr_t KERNEL_END   = 0;

// ======================
// Funções auxiliares
// ======================

void irq_remap() {
    uint8_t a1;

    a1 = 0xFF;

    // Inicializa PICs
    outb(0x20, 0x11); // ICW1 mestre
    outb(0xA0, 0x11); // ICW1 escravo

    outb(0x21, 0x20); // ICW2 mestre = 0x20
    outb(0xA1, 0x28); // ICW2 escravo = 0x28

    outb(0x21, 0x04); // ICW3 mestre: IR2 tem escravo
    outb(0xA1, 0x02); // ICW3 escravo: conectado a IR2 do mestre

    outb(0x21, 0x01); // ICW4 8086
    outb(0xA1, 0x01); // ICW4 8086

    // Restaura máscaras
    a1 &= ~((1 << 0) | (1 << 1));
    outb(0x21, a1);
    outb(0xA1, 0xFF);
}

void pit_init(uint32_t freq) {
    uint32_t divisor = 1193180 / freq;

    outb(0x43, 0x36); // modo 3 (square wave)
    outb(0x40, divisor & 0xFF);
    outb(0x40, (divisor >> 8) & 0xFF);
}

// ======================
// Memory Management
// ======================

void add_addr(uint32_t addr, uint32_t len, uint32_t flags) {
    if (len == 0) return;

    if (free_page_count >= MAX_FREE_PAGES)
        return;

    struct pages *p = &free_pages[free_page_count++];
    p->paddr  = addr;
    p->size   = len;
    p->status = flags;

    kprintf("ADDR: 0x%lx, len: %u, flags: %u\n", addr, len, flags);
}

void tags(struct multiboot_tag *tags, uint32_t total_size) {
    uint8_t *ptr = (uint8_t*)tags;
    struct multiboot_tag *tag;

    // =========================
    // 1️⃣ Descobrir KERNEL_END
    // =========================
    while (ptr < (uint8_t*)tags + total_size) {
        tag = (struct multiboot_tag*)ptr;

        if (tag->type == MULTIBOOT_TAG_TYPE_END) break;

        if (tag->type == MULTIBOOT_TAG_TYPE_ELF_SECTIONS) {
            struct multiboot_tag_elf_sections *elf = (void*)tag;
            struct elf_section_header *sh = (void*)elf->sections;

            for (uint32_t i = 0; i < elf->num; i++) {
                struct elf_section_header *sec =
                    (void*)((uint8_t*)sh + i * elf->entsize);

                if (sec->addr && sec->size) {
                    uint64_t end = sec->addr + sec->size;
                    if (end > KERNEL_END)
                        KERNEL_END = end;
                }
            }
        }

        if (tag->type == MULTIBOOT_TAG_TYPE_FRAMEBUFFER) {
            struct multiboot_tag_framebuffer *f = (struct multiboot_tag_framebuffer *)tag;
            uint64_t faddr = f->common.framebuffer_addr;
            if (faddr > 0xFFFFFFFF) {
                reboot();
            }
            framebuffer        = (uint32_t)faddr;
            framebuffer_pitch  = f->common.framebuffer_pitch;
            framebuffer_width  = f->common.framebuffer_width;
            framebuffer_height = f->common.framebuffer_height;
            framebuffer_bpp    = f->common.framebuffer_bpp;
            if (framebuffer_bpp != 32) {
                reboot();
            }

            if (f->common.framebuffer_type != MULTIBOOT_FRAMEBUFFER_TYPE_RGB) {
                reboot();
            }
        }


        ptr += (tag->size + 7) & ~7;
    }

    // 🔥 Alinha KERNEL_END para página
    KERNEL_END = (KERNEL_END + 0xFFF) & ~0xFFF;

    // =========================
    // 2️⃣ Processar mmap
    // =========================
    ptr = (uint8_t*)tags;

    while (ptr < (uint8_t*)tags + total_size) {
        tag = (struct multiboot_tag*)ptr;

        if (tag->type == MULTIBOOT_TAG_TYPE_END) break;

        if (tag->type == MULTIBOOT_TAG_TYPE_MMAP) {
            struct multiboot_tag_mmap *mmap = (void*)tag;

            uint8_t *end_ptr = (uint8_t*)mmap + mmap->size;

            for (multiboot_memory_map_t *entry = mmap->entries;
                 (uint8_t*)entry < end_ptr;
                 entry = (void*)((uint8_t*)entry + mmap->entry_size)) {

                if (entry->type != MULTIBOOT_MEMORY_AVAILABLE)
                    continue;

                uint64_t start = entry->addr;
                uint64_t end   = entry->addr + entry->len;

                if (entry->len == 0 || end <= start)
                    continue;

                // corta região antes do kernel
                if (end <= KERNEL_START)
                    continue;

                if (start < KERNEL_END)
                    start = KERNEL_END;

                if (start >= end)
                    continue;

                // 🔥 Limita a 32-bit
                if (start >= 0x100000000ULL)
                    continue;

                if (end > 0x100000000ULL)
                    end = 0x100000000ULL;

                uint32_t size = (uint32_t)(end - start);

                add_addr((uint32_t)start, size, AVAILABLE);
            }
        }

        ptr += (tag->size + 7) & ~7;
    }
}

int sleep(int seconds) {
    int seconds_passed = 0;
    uint32_t prev_tick = ticks / 100; // segundos completos
    asm volatile ("sti");
    while (seconds_passed < seconds) {
        uint32_t curr_tick = ticks / 100;
        if (curr_tick != prev_tick) {
            seconds_passed++;
            prev_tick = curr_tick;
        }
        asm volatile ("hlt");
    }
    return 0;
}

// ======================
// Kernel Entry Point
// ======================

typedef struct {
    uint32_t total_size;
    uint32_t reserved;
} info_multiboot2;

void shutdown() {
    // QEMU
    outw(0x604, 0x2000);

    // Bochs
    outw(0xB004, 0x2000);

    // fallback
    while (1) {
        asm volatile("cli");
        asm volatile("hlt");
    }
}

void reboot() {
    // espera buffer ficar vazio
    while (inb(0x64) & 0x02);

    outb(0x64, 0xFE);

    // se falhar, trava
    while (1) {
        asm volatile("hlt");
    }
}

int atoi(const char *str) {
    int result = 0;
    int sign = 1;

    // pular espaços
    while (*str == ' ' || *str == '\t')
        str++;

    // sinal
    if (*str == '-') {
        sign = -1;
        str++;
    } else if (*str == '+') {
        str++;
    }

    // números
    while (*str >= '0' && *str <= '9') {
        result = result * 10 + (*str - '0');
        str++;
    }

    return result * sign;
}

void kmain(void *multiboot2_info, void *gdt, void *tss_stack_top) {
    pit_init(100);
    //disable_cursor();
    init_serial();
    com1_puts("\033c");
    clear_video();
    irq_remap();
    info_multiboot2 *info = (info_multiboot2*)multiboot2_info;
    uint32_t total_size = info->total_size;

    // Inicializa memória
    tags((struct multiboot_tag*)((uint8_t*)info + sizeof(info_multiboot2)), total_size);
    init_heap();

    print("Penguinix!\n");

    print("Iniciando IDT...\n");
    idt_init();

    print("Iniciando Paging...\n");
    paging_init();
    enable_paging(page_directory);
    uint32_t size = framebuffer_pitch * framebuffer_height;
    uint32_t start = framebuffer & ~0xFFF;
uint32_t end = (framebuffer + size + 0xFFF) & ~0xFFF;

for (uint32_t i = start; i < end; i += 0x1000) {
    kernel_map(i, i, PAGE_PRESENT | PAGE_WRITE);
}
    print("Paging ativo!\n");

userspace_init();

    // Agora habilita interrupções
    kprintf("Iniciando Shell Simples...\n");
    int i = 0;
    asm volatile("sti");
    char c = 0;
    print("# ");
while (1) {
    asm volatile ("hlt");

    if (last_c == 0)
        continue;

    char c = last_c;
    last_c = 0; // 🔥 limpa imediatamente

    if (c == '\b') {
        if (i > 0) {
            i--;
            buffer[i] = '\0';

        }
    }
    else if (c == '\n') {
        buffer[i] = '\0';

        if (i > 0) {
            if (strcmp(buffer, "version", strlen("version")) == 0) {
                kprintf("Penguinux v1.0 beta\n");
            } else if (strcmp(buffer, "clear") == 0) {
                com1_puts("\033c");
                clear_video();
            } else if (strcmp(buffer, "shutdown") == 0) {
                shutdown();
            } else if (strncmp(buffer, "sleep ", strlen("sleep ")) == 0) {
                char buf[8192 - 5] = {0};
                int i = 5;
                int v = 0;
                while (buffer[i]) { buf[v++] = buffer[i++]; };
                int num = atoi(buf);
                if (num < 0) { num = 0; }
                sleep(num);
                last_c = 0;
            } else if (strcmp(buffer, "time") == 0) {
                kprintf("Time: %d\n", (int)(ticks / 100));
            } else if (strcmp(buffer, "reboot") == 0) {
                reboot();
            } else if (buffer[0] == 'e' && buffer[1] == 'c' && buffer[2] == 'h' && buffer[3] == 'o' && (buffer[4] == ' ' || buffer[4] == '\0')) {
                if (buffer[4] == '\0') {
                    print("\n");
                } else {
                    char *string = &buffer[4] + 1;
                    while (*string) {
                        while (*string == '\'' || *string == '"') { string++; }
                        print_char(*string++);
                    }
                    print_char('\n');
                }
            } else if (strcmp(buffer, "exit") == 0) {
                shutdown();
            } else if (strcmp(buffer, "breakpoint") == 0) {
                asm volatile ("int3");
            } else if (strcmp(buffer, "help") == 0) {
                kprintf("Commands:\n");
                kprintf("- version: Print the version of kernel\n");
                kprintf("- clear: Clear the screen\n");
                kprintf("- shutdown: Shutdown your computer\n");
                kprintf("- sleep: Sleep for n seconds\n");
                kprintf("- time: Print the current time starting with init of shell\n");
                kprintf("- reboot: Reboot your computer\n");
                kprintf("- echo: prints the string that your put in the argument\n");
                kprintf("- exit: Exit of shell and shutdown your computer\n");
                kprintf("- breakpoint: Cause a Breakpoint for Debug\n");
                kprintf("- help: Print this message\n");
            } else {
                kprintf("No such command: %s\n", buffer);
            }
            print("# ");
        } else {
            print("# ");
        }

        // reset buffer
        i = 0;
        buffer[0] = '\0';
    }
    else {
        if (i < BUFFER_SIZE - 1) {
            buffer[i++] = c;
            buffer[i] = '\0';
        }
    }
}
}
