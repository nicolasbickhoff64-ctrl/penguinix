#include "print.h"
#include <stdarg.h>
#include <stdint.h>

#define PORT 0x3f8

void init_serial() {
    outb(PORT + 1, 0x00);    // Disable all interrupts
    outb(PORT + 3, 0x80);    // Enable DLAB
    outb(PORT + 0, 0x03);    // Divisor lo byte (38400 baud)
    outb(PORT + 1, 0x00);    // Divisor hi byte
    outb(PORT + 3, 0x03);    // 8 bits, no parity, 1 stop bit
    outb(PORT + 2, 0xC7);    // Enable FIFO, clear
    outb(PORT + 4, 0x0B);    // Enable IRQs, RTS/DSR
}

int com1_putc(char c) {
    while ((inb(PORT + 5) & 0x20) == 0);
    outb(PORT, c);
    return 1;
}

int com1_puts(char *s) {
    int count = 0;
    if (!s) return 0;
    while (*s) {
        com1_putc(*s++);
        count++;
    }
    return count;
}

void putpixel(int x, int y, uint32_t color) {
    uint32_t *fb = (uint32_t*)framebuffer;

    fb[y * (framebuffer_pitch / 4) + x] = color;
}

extern const uint8_t font[4096];

void draw_char(int x, int y, char c, uint32_t fg, uint32_t bg) {
    uint8_t *glyph = (uint8_t*)&font[(uint8_t)c * 16];

    for (int row = 0; row < 16; row++) {
        uint8_t line = glyph[row];

        for (int col = 0; col < 8; col++) {
            if (line & (1 << (7 - col))) {
                putpixel(x + col, y + row, fg);
            } else {
                putpixel(x + col, y + row, bg);
            }
        }
    }
}

void draw_string(int x, int y, const char *s, uint32_t fg, uint32_t bg) {
    while (*s) {
        draw_char(x, y, *s, fg, bg);
        x += 8;
        s++;
    }
}

int cursor_x = 0;
int cursor_y = 0;

void clear_video() {
    for (int y = 0; y < framebuffer_height; y++) {
        for (int x = 0; x < framebuffer_width; x++) {
            putpixel(x, y, 0x00000000);
        }
    }
    cursor_x = 0;
    cursor_y = 0;
}

int fb_print_char(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y += 16;
    } else if (c == '\0') {
        asm volatile ("nop");
    } else {
        draw_char(cursor_x, cursor_y, c, 0xFFFFFF, 0x000000);
        cursor_x += 8;
    }

    if (cursor_x >= framebuffer_width) {
        cursor_x = 0;
        cursor_y += 16;
    }

    if (cursor_y + 16 > framebuffer_height) {
        fb_scroll();
    }

    return 1;
}

void fb_scroll() {
    uint32_t *fb = (uint32_t*)framebuffer;  // garante que é ponteiro
    uint32_t row_pixels = framebuffer_pitch / 4; // cada pixel 4 bytes
    uint32_t scroll_lines = 16; // altura do caractere

    // move tudo para cima
    memmove(
        fb,
        fb + row_pixels * scroll_lines,
        (framebuffer_height - scroll_lines) * row_pixels * sizeof(uint32_t)
    );

    // limpa a última linha
    memset(
        fb + row_pixels * (framebuffer_height - scroll_lines),
        0,
        scroll_lines * row_pixels * sizeof(uint32_t)
    );

    cursor_y -= scroll_lines;
}

int fb_print(const char *s) {
    int total = 0;
    while (*s) { if (*s == '\x1B' && *(s+1) == 'c') { clear_video(); total += 2; s += 2; continue; } fb_print_char(*s++); total++; }
    return total;
}

int print_char(char c) {
    fb_print_char(c);
    com1_putc(c);
    return 1;
}

int print(const char *s) {
    int total = 0;
    while (s[total]) total++;
    fb_print(s);
    com1_puts(s);
    return total;
}

int print_hex32(uint32_t n) {
    char hex[] = "0123456789ABCDEF";
    for (int i = 28; i >= 0; i -= 4) {
        print_char(hex[(n >> i) & 0xF]);
    }
    return 8;
}

int print_hex64(uint64_t n) {
    print_hex32((uint32_t)(n >> 32));
    print_hex32((uint32_t)(n & 0xFFFFFFFF));
    return 16;
}

int print_hex(void* ptr) {
    int total = 0;
    uintptr_t value = (uintptr_t)ptr;

#if UINTPTR_MAX == 0xFFFFFFFF
    total += print_hex32((uint32_t)ptr);
#elif UINTPTR_MAX == 0xFFFFFFFFFFFFFFFF
    total += print_hex64((uint64_t)ptr);
#endif

    return total;
}

int print_pointer(void* ptr) {
    int total = 0;

    total += print("0x");

    uintptr_t value = (uintptr_t)ptr;

#if UINTPTR_MAX == 0xFFFFFFFF
    total += print_hex32((uint32_t)value);
#elif UINTPTR_MAX == 0xFFFFFFFFFFFFFFFF
    total += print_hex64((uint64_t)value);
#endif

    return total;
}

int print_pointer32(void* ptr) {
    print("0x");
    print_hex32((uint32_t)ptr);
    return 10;
}

int print_pointer64(void* ptr) {
    print("0x");
    print_hex64((uint64_t)ptr);
    return 18;
}

int print_dec(int n) {
    int total = 0;
    unsigned int u;

    if (n < 0) {
        print_char('-');
        total++;
        u = (unsigned int)(-(n + 1)) + 1; // corrige INT_MIN
    } else {
        u = (unsigned int)n;
    }

    if (u >= 10) total += print_dec(u / 10);
    print_char('0' + (u % 10));
    total++;

    return total;
}

int print_uint(uint32_t n) {
    int total = 0;
    if (n >= 10)
        total += print_uint(n / 10);
    total += print_char('0' + (n % 10));
    return total;
}

static int in_kprintf = 0;

int kprintf(const char *fmt, ...) {
    if (!fmt) return 0;

    // proteção contra recursão (#PF dentro do kprintf)
    if (in_kprintf) return 0;
    in_kprintf = 1;

    va_list args;
    va_start(args, fmt);

    int total = 0;
    const char *ptr = fmt;

    while (*ptr) {
        if (*ptr != '%') {
            total += print_char(*ptr++);
            continue;
        }

        ptr++; // pula '%'

        // fim inesperado tipo "%\0"
        if (!*ptr) break;

        switch (*ptr) {

            case 's': {
                char *s = va_arg(args, char*);
                if (!s) s = "(null)";

                // limite pra evitar loop em ponteiro inválido
                for (int i = 0; i < 256 && s[i]; i++) {
                    print_char(s[i]);
                    total++;
                }
                break;
            }


            case 'c': {
                char ch = (char)va_arg(args, int);
                total += print_char(ch);
                break;
            }

            case 'd': {
                int num = va_arg(args, int);
                total += print_dec(num);
                break;
            }

            case 'x': {
                uint32_t hex = va_arg(args, uint32_t);
                total += print_hex32(hex);
                break;
            }

            case 'p': {
                void *pval = va_arg(args, void*);
                total += print_pointer(pval);
                break;
            }

            case 'l': {
                // checar limites antes de acessar ptr[1], ptr[2]
                if (ptr[1] && ptr[1] == 'x') {
                    unsigned long hex = va_arg(args, unsigned long);
                    total += print_hex32((uint32_t)hex);
                    ptr++; // consumir 'x'
                }
                else if (ptr[1] && ptr[2] && ptr[1] == 'l' && ptr[2] == 'x') {
                    unsigned long long hex = va_arg(args, unsigned long long);
                    total += print_hex64(hex);
                    ptr += 2; // consumir "lx"
                }
                else {
                    // fallback seguro
                    total += print_char('l');
                }
                break;
            }

            case '%': {
                total += print_char('%');
                break;
            }
            case 'u': {
                uint32_t n = va_arg(args, uint32_t);
                print_uint(n);
                break;
            }

            default: {
                // imprime literalmente se não reconhecido
                total += print_char('%');
                total += print_char(*ptr);
                break;
            }
        }

        ptr++;
    }

    va_end(args);
    in_kprintf = 0;
    return total;
}
