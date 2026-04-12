;--------------------------------------------
; Bootloader ASM 32-bit com TSS, GDT e kernel stack
;--------------------------------------------
bits 32

section .multiboot2
align 8
header_s:
    dd 0xe85250d6
    dd 0
    dd header_e - header_s
    dd -(0xe85250d6 + 0 + (header_e - header_s))
align 8
fb_s:
    dw 5
    dw 1
    dd fb_e - fb_s
    dd 1024
    dd 768
    dd 32
fb_e:
align 8
    dw 0
    dw 0
    dd 8
header_e:


section .rodata

align 16

global font
font:
    incbin "kernel/fonts/font.bin"

section .bss
align 16
; Stack do kernel
stack_bottom: resb 16384
stack_top:

; Stack do TSS
tss_stack: resb 16384
tss_stack_top:

; TSS
align 16
kernel_tss: resb 104       ; tamanho mínimo de TSS 32-bit

section .data
align 8
;------------------------
; GDT: 0x00 NULL, 0x08 kernel code, 0x10 kernel data
;      0x18 user code, 0x20 user data, 0x28 TSS
;------------------------
global gdt_start
global gdtr
gdt_start:
    dq 0x0000000000000000       ; NULL
    dq 0x00CF9A000000FFFF       ; Kernel code
    dq 0x00CF92000000FFFF       ; Kernel data
    dq 0x00CFFA000000FFFF       ; User code
    dq 0x00CFF2000000FFFF       ; User data
    dq 0                        ; TSS descriptor (preenchido abaixo)
    dq 0                        ; LDT descriptor (preenchido quando pular pro userspace)

gdt_end:

gdtr:
    dw gdt_end - gdt_start - 1
    dd gdt_start

section .text
global _start
extern kmain

_start:

    ; -----------------------
    ; Inicializar TSS
    ; -----------------------
    mov eax, tss_stack_top
    mov [kernel_tss + 4], eax       ; ESP0
    mov word [kernel_tss + 8], 0x10 ; SS0 = kernel data segment
    mov word [kernel_tss + 102], 104 ; I/O map base = tamanho TSS

    ; -----------------------
    ; Preencher descriptor TSS corretamente na GDT
    ; -----------------------
    mov eax, kernel_tss          ; Base da TSS

    mov word [gdt_start + 5*8 + 0], 103   ; Limite low (104 bytes)
    mov word [gdt_start + 5*8 + 2], ax    ; Base low bits 0-15
    shr eax, 16
    mov byte [gdt_start + 5*8 + 4], al    ; Base mid bits 16-23
    mov byte [gdt_start + 5*8 + 5], 0x89  ; Type=0x9, S=0, DPL=0, P=1
    mov byte [gdt_start + 5*8 + 6], 0x00  ; Limit high bits 16-19 + Flags
    mov byte [gdt_start + 5*8 + 7], ah    ; Base high bits 24-31

    ; -----------------------
    ; Carregar GDT
    ; -----------------------
    lgdt [gdtr]

    ; -----------------------
    ; Far jump para atualizar CS
    ; -----------------------
    jmp 0x08:flush

flush:
    ; -----------------------
    ; Carregar segmentos de dados e stack
    ; -----------------------
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, stack_top

    ; -----------------------
    ; Carregar TSS
    ; -----------------------
    mov ax, 5*8       ; Selector do TSS
    ltr ax

    ; -----------------------
    ; Chamar kernel main
    ; -----------------------
    push ebx
    call kmain

.halt:
    cli
    hlt
    jmp .halt
