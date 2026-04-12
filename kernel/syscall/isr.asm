bits 32
global isr_syscall
extern syscall_handler

isr_syscall:
    pusha                    ; salva registradores gerais

    push ds
    push es
    push fs
    push gs

    mov ax, 0x10             ; kernel data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp

    call syscall_handler

    add esp, 4

    pop gs
    pop fs
    pop es
    pop ds

    popa                     ; restaura registradores
    iret
