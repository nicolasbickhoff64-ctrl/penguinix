bits 32
global isr_general_fault
extern general_fault_handler

isr_general_fault:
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

    call general_fault_handler

    add esp, 4               ; remove argumento

    pop gs
    pop fs
    pop es
    pop ds

    popa                     ; restaura registradores
    add esp, 4
    iret
