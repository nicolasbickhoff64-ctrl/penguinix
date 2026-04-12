#include "regs.h"

void debug(generic_regs_t *regs) {
    kprintf("EDI: 0x%lx\n", regs->edi);
    kprintf("ESI: 0x%lx\n", regs->esi);
    kprintf("EBP: 0x%lx\n", regs->ebp);
    kprintf("ESP (old value): 0x%lx\n", regs->esp);
    kprintf("EBX: 0x%lx\n", regs->ebx);
    kprintf("EDX: 0x%lx\n", regs->edx);
    kprintf("ECX: 0x%lx\n", regs->ecx);
    kprintf("EAX: 0x%lx\n", regs->eax);
    kprintf("EIP (old): 0x%lx\n", regs->eip);
    kprintf("CS: 0x%lx\n", regs->cs);
    kprintf("EFLAGS: 0x%lx\n", regs->eflags);
    kprintf("DS: 0x%lx\n", regs->ds);
    kprintf("ES: 0x%lx\n", regs->es);
    kprintf("FS: 0x%lx\n", regs->fs);
    kprintf("GS: 0x%lx\n", regs->gs);
    kprintf("8 bytes do opcode: %llx\n", *(uint64_t*)regs->eip);
}

void debug_user(user_generic_regs_t *regs) {
    kprintf("EDI: 0x%lx\n", regs->edi);
    kprintf("ESI: 0x%lx\n", regs->esi);
    kprintf("EBP: 0x%lx\n", regs->ebp);
    kprintf("ESP (old value): 0x%lx\n", regs->esp);
    kprintf("EBX: 0x%lx\n", regs->ebx);
    kprintf("EDX: 0x%lx\n", regs->edx);
    kprintf("ECX: 0x%lx\n", regs->ecx);
    kprintf("EAX: 0x%lx\n", regs->eax);
    kprintf("EIP (old): 0x%lx\n", regs->eip);
    kprintf("CS: 0x%lx\n", regs->cs);
    kprintf("EFLAGS: 0x%lx\n", regs->eflags);
    kprintf("DS: 0x%lx\n", regs->ds);
    kprintf("ES: 0x%lx\n", regs->es);
    kprintf("FS: 0x%lx\n", regs->fs);
    kprintf("GS: 0x%lx\n", regs->gs);
    kprintf("ESP (user): 0x%lx\n", regs->user_esp);
    kprintf("SS: 0x%lx\n", regs->ss);
    kprintf("8 bytes do opcode: %llx\n", *(uint64_t*)regs->eip);
}

void debug_gp_user(user_gp_regs_t *regs) {
    kprintf("EDI: 0x%lx\n", regs->edi);
    kprintf("ESI: 0x%lx\n", regs->esi);
    kprintf("EBP: 0x%lx\n", regs->ebp);
    kprintf("ESP (old value): 0x%lx\n", regs->esp);
    kprintf("EBX: 0x%lx\n", regs->ebx);
    kprintf("EDX: 0x%lx\n", regs->edx);
    kprintf("ECX: 0x%lx\n", regs->ecx);
    kprintf("EAX: 0x%lx\n", regs->eax);
    kprintf("EIP (old): 0x%lx\n", regs->eip);
    kprintf("CS: 0x%lx\n", regs->cs);
    kprintf("EFLAGS: 0x%lx\n", regs->eflags);
    kprintf("DS: 0x%lx\n", regs->ds);
    kprintf("ES: 0x%lx\n", regs->es);
    kprintf("FS: 0x%lx\n", regs->fs);
    kprintf("GS: 0x%lx\n", regs->gs);
    kprintf("ESP (user): 0x%lx\n", regs->user_esp);
    kprintf("SS: 0x%lx\n", regs->ss);
    kprintf("8 bytes do opcode: %llx\n", *(uint64_t*)regs->eip);
}

void debug_gp(gp_regs_t *regs) {
    kprintf("EDI: 0x%lx\n", regs->edi);
    kprintf("ESI: 0x%lx\n", regs->esi);
    kprintf("EBP: 0x%lx\n", regs->ebp);
    kprintf("ESP (old value): 0x%lx\n", regs->esp);
    kprintf("EBX: 0x%lx\n", regs->ebx);
    kprintf("EDX: 0x%lx\n", regs->edx);
    kprintf("ECX: 0x%lx\n", regs->ecx);
    kprintf("EAX: 0x%lx\n", regs->eax);
    kprintf("EIP (old): 0x%lx\n", regs->eip);
    kprintf("CS: 0x%lx\n", regs->cs);
    kprintf("EFLAGS: 0x%lx\n", regs->eflags);
    kprintf("DS: 0x%lx\n", regs->ds);
    kprintf("ES: 0x%lx\n", regs->es);
    kprintf("FS: 0x%lx\n", regs->fs);
    kprintf("GS: 0x%lx\n", regs->gs);
    kprintf("8 bytes do opcode: %llx\n", *(uint64_t*)regs->eip);
}
