global irq1
extern irq1_handler

irq1:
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

    call irq1_handler  ; chama função C

    pop gs
    pop fs
    pop es
    pop ds
    popa                   ; restaura registradores
    iret                   ; volta da interrupção
