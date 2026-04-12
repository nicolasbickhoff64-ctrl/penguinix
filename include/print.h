// print.h
#ifndef PRINT_H
#define PRINT_H

#include <stdint.h>

static inline uint8_t inb(uint16_t port)
{
    uint8_t ret;
    __asm__ volatile ( "inb %1, %0"
                   : "=a"(ret)
                   : "Nd"(port)
                   : "memory");
    return ret;
}

// Escreve um byte na porta I/O
static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile ( "outb %0, %1"
                   : : "a"(val), "Nd"(port)
                   : "memory");
}

static inline void outw(uint16_t port, uint16_t val)
{
    asm volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint16_t inw(uint16_t port)
{
    uint16_t ret;
    asm volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

extern int cursor_x;
extern int cursor_y;
extern uint32_t framebuffer;
extern uint32_t framebuffer_pitch;
extern uint32_t framebuffer_width;
extern uint32_t framebuffer_height;
extern uint8_t  framebuffer_bpp;
extern uint8_t  framebuffer_type;

void fb_scroll();
void init_serial(void);
int com1_putc(char c);
int com1_puts(char *s);
void putpixel(int x, int y, uint32_t color);
void draw_char(int x, int y, char c, uint32_t fg, uint32_t bg);
void draw_string(int x, int y, const char *s, uint32_t fg, uint32_t bg);
void clear_video();
int fb_print_char(char c);
int fb_print(const char *s);
int print_char(char c);
int print(const char *s);
int print_hex(void* ptr);
int print_hex32(uint32_t n);
int print_hex64(uint64_t n);
int print_pointer(void* ptr);
int print_pointer32(void* ptr);
int print_pointer64(void* ptr);
int print_dec(int n);
int print_uint(uint32_t n);
int kprintf(const char *fmt, ...);

#endif
