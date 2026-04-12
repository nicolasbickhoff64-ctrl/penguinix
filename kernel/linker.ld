/* kernel.ld */
ENTRY(_start)

SECTIONS
{
    /* Base do kernel físico */
    . = 1M;  /* endereço físico de carregamento */

    .boot : {
        KEEP(*(.multiboot2*))
    }

    .text : {
        *(.text)
    }

    .rodata : {
        *(.rodata)
    }

    .data : {
        *(.data)
    }

    .bss : {
        *(.bss)
        *(COMMON)
    }

    /DISCARD/ :
    {
        *(.eh_frame)    /* Informações de exceção/unwind */
        *(.note.GNU-stack) /* Marcação de pilha executável/não executável */
        *(.comment)     /* Opcional: descarta comentários do compilador */
        *(.interp)      /* Opcional: usado em executáveis dinâmicos */
    }
}
