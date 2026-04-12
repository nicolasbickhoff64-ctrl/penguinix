#include "print.h"
#include <stddef.h>
#include "regs.h"
#include "pid.h"

extern uint64_t gdt_entry[7];

#define EPERM 1
#define ENOENT 2
#define EIO 5
#define EACESS 13
#define EFAULT 14
#define EEXIST 17
#define EINVAL 22
#define EMFILE 24
#define ENOSPC 28
#define ENOSYS 38

struct utsname {
    char sysname[65];    /* Operating system name (e.g., "Linux") */
    char nodename[65];   /* Name within communications network
                          to which the node is attached, if any */
    char release[65];    /* Operating system release
                          (e.g., "2.6.28") */
    char version[65];    /* Operating system version */
    char machine[65];    /* Hardware type identifier */
    char domainname[65]; /* NIS or YP domain name */
};

struct user_desc {
    uint32_t entry_number;
    uint32_t base_addr;
    uint32_t limit;
    uint32_t seg_32bit:1;
    uint32_t contents:2;
    uint32_t read_exec_only:1;
    uint32_t limit_in_pages:1;
    uint32_t seg_not_present:1;
    uint32_t useable:1;
};

struct iovec {
    void  *iov_base;  // ponteiro pro buffer
    size_t iov_len;   // tamanho
};

extern char last_c;

int find_free_ldt_slot() {
    for (int i = 1; i < 8; i++) {  // 👈 começa em 1
        uint64_t desc = ((uint64_t*)ldt)[i];
        if (!(desc & (1ULL << 47))) {
            return i;  // 👈 SEM +1
        }
    }
    return -1;
}

ssize_t sys_write(int fd, const void *buf, size_t n) {
    if (!buf) return -EFAULT;
    uint8_t *p = (uint8_t*)buf;
    int i = 0;
    ssize_t total = 0;
    while (i < n) {
        if (fd == 1 || fd == 2) {
            if (p[i] == '\x1B' && p[i+1] == 'c') { clear_video(); com1_puts("\033c"); total += 2; i += 2; continue; }
            print_char(p[i++]);
            total++;
        }
    }
    return total;
}

ssize_t sys_writev(int fd, struct iovec *iov, int iovcnt) {
    ssize_t total = 0;
    for (int i = 0; i < iovcnt; i++) {
         const void *str = iov[i].iov_base;
         size_t s = iov[i].iov_len;
         total += sys_write(fd, str, s);
    }
    return total;
}

ssize_t sys_readv(int fd, struct iovec *iov, int iovcnt) {
    ssize_t total = 0;
    for (int i = 0; i < iovcnt; i++) {
         void *buf = iov[i].iov_base;
         size_t s = iov[i].iov_len;
         total += sys_read(fd, buf, s);
    }
    return total;
}

uint64_t make_segment_descriptor(uint32_t base, uint32_t limit, 
                                 uint8_t type, uint8_t s, uint8_t dpl, 
                                 uint8_t present, uint8_t db, uint8_t gran) {
    uint64_t desc = 0;

    desc  = (limit & 0xFFFFULL);
    desc |= ((base & 0xFFFFULL) << 16);
    desc |= (((base >> 16) & 0xFFULL) << 32);
    desc |= ((uint64_t)(type & 0xF) << 40);
    desc |= ((uint64_t)(s & 0x1) << 44);
    desc |= ((uint64_t)(dpl & 0x3) << 45);
    desc |= ((uint64_t)(present & 0x1) << 47);
    desc |= (((limit >> 16) & 0xFULL) << 48);
    desc |= ((uint64_t)(db & 0x1) << 54);
    desc |= ((uint64_t)(gran & 0x1) << 55);
    desc |= (((base >> 24) & 0xFFULL) << 56);

    return desc;
}

int sys_modify_ldt(int func, struct user_desc *desc, unsigned long size) {
    if(func != 1) return -38;
    if(size < sizeof(struct user_desc)) return -22;

    int slot = (desc->entry_number == -1) 
               ? find_free_ldt_slot() 
               : desc->entry_number;

    
    ((uint64_t*)ldt)[slot] = make_segment_descriptor(
        desc->base_addr,
        desc->limit,
        0x2,
        1,
        3,
        1,
        desc->seg_32bit,
        desc->limit_in_pages
    );

    return slot;
}

ssize_t sys_read(int fd, void *buf, size_t n) {
    if (!buf) return -EFAULT;
    uint8_t *p = (uint8_t*)buf;
    int i = 0;
    if (fd == 0) {
        asm volatile ("sti");
        while (i < n) {
            asm volatile ("hlt");
            if (!last_c) continue;
            uint8_t c = last_c;
            last_c = 0;
            if (c == '\b') { i--; if (i <= 0) { i = 0; } continue; }
            p[i++] = c;
            if (c == '\n') { break; }
        }
    }
    return (ssize_t)i;
}

void sys_exit(int code) {
    current_process->status = ZOMBIE;
}

int sys_uname(struct utsname *buf) {
    if (!buf) return -EFAULT;
    strcpy(buf->sysname, "Penguinix");
    strcpy(buf->nodename, "penguinix");
    strcpy(buf->release, "0.0.4-beta");
    strcpy(buf->version, "Penguinux build version 0.0.4-beta");
    strcpy(buf->machine, "i686");
    return 0;
}

void syscall_handler(user_generic_regs_t *regs) {
    //com1_puts("SYSCALL!\n");
    //debug_user(regs);
    memcpy(regs, &current_process->regs, sizeof(user_generic_regs_t));
    switch (regs->eax) {
        case 137: { regs->eax = (long)sys_uname((struct utsname*)regs->ebx); break; }
        case 123: { regs->eax = (long)sys_modify_ldt((int)regs->ebx, (struct user_desc*)regs->ecx, (unsigned long)regs->edx); break; }
        case 146: { regs->eax = (long)sys_writev((int)regs->ebx, (struct iovec*)regs->ecx, (int)regs->edx); break; }
	case 145: { regs->eax = (long)sys_readv((int)regs->ebx, (struct iovec*)regs->ecx, (int)regs->edx); break; }
        case 1: {
            sys_exit((int)regs->ebx);
            if (current_process->pid == 1) { while (1) asm volatile ("cli"); asm volatile ("hlt"); }
            //void *entry = get_entry(current_process->pid - 1);
            //init_process(current_process->pid - 1);
            //regs->eip = (uint32_t)entry;
            break;
        }
	case 252: { while (1) asm volatile ("cli"); asm volatile ("hlt"); }
        case 4: { regs->eax = (long)sys_write((int)regs->ebx, (const char*)regs->ecx, (size_t)regs->edx); break; }
	case 3: { regs->eax = (long)sys_read((int)regs->ebx, (char*)regs->ecx, (size_t)regs->edx); break; }
        //case 2: { process_t *p = clone_process(current_process); restaurar_contexto(p); break; }
	default: { regs->eax = -ENOSYS; break; }
    }
}
