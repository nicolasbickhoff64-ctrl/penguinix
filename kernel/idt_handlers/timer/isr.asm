global irq0
extern irq0_handler

irq0:
    pusha                  ; salva EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI
    push ds
    push es
    push fs
    push gs

    mov ax, 0x10       ; kernel data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    call irq0_handler  ; chama função C

    pop gs
    pop fs
    pop es
    pop ds
    popa                   ; restaura registradores
    iret                   ; volta da interrupção
