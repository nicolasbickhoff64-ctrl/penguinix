#include <stdint.h>
#include "print.h"
#include "map.h"  // para kernel_map() e kmalloc_page_aligned
#include "regs.h"
#include "pid.h"

extern uint32_t *user_pd;
extern uint32_t page_directory[1024];

void page_fault_handler(long *stack) {
    uint32_t fault_addr;
    asm volatile("mov %%cr2, %0" : "=r"(fault_addr));

    uint32_t err = stack[0];
    generic_regs_t *regs = (generic_regs_t*)(stack + 1);
    int ring = regs->cs & 0x3;
    user_generic_regs_t *user_regs = 0;

    uint32_t page = fault_addr & 0xFFFFF000;

    // só mapear se página não presente
    if (!(err & 1)) {
        if (find_vma(page)) {
            struct vma *v = find_vma_pointer(page);
            uint32_t new_page = (uint32_t)kmalloc_page_aligned(1);
            kernel_map(page, new_page, v->prot);

            asm volatile("invlpg (%0)" :: "r"(page) : "memory");
            return;
        }
        if (ring == 3) {
            if (find_user_vma(page)) {
                struct vma *v = find_user_vma_pointer(page);
                uint32_t new_page = (uint32_t)kmalloc_page_aligned(1);
                generic_map(page, new_page, v->prot, user_pd);
                asm volatile("invlpg (%0)" :: "r"(page) : "memory");
                return;
            }
        }
    }
    if (ring == 0) {
        kprintf("#PF: address 0x%lx caused kernel panic!\n", fault_addr);
    } else {
        kprintf("Killing Process %d with SIGSEGV (addr=0x%llx)\n", current_process->pid, fault_addr);
            current_process->signals.pending_signal = SIGSEGV;
            current_process->signals.siginfo.si_signo = SIGSEGV;
            current_process->signals.siginfo.si_code = SEGV_MAPERR;
            current_process->signals.siginfo.si_addr = (void*)fault_addr;
            current_process->signals.siginfo.si_pid = current_process->pid;
            if (current_process->pid == 1) { while (1) asm volatile ("cli"); asm volatile ("hlt"); }
            //void *entry = get_entry(current_process->pid - 1);
            //init_process(current_process->pid - 1);
            //user_regs = regs;
            //user_regs->eip = (uint32_t)entry;
            return;
     }

    if (ring == 0) {
        debug(regs);
    } else if (ring == 3) {
        user_regs = regs;
        debug_user(user_regs);
    }

    while (1) {
        asm volatile ("hlt");
    }
}
