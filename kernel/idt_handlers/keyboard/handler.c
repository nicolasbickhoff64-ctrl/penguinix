#include <stdint.h>
#include "print.h"

int shiftPressioned = 0;
int lshift = 0;
int rshift = 0;
char last_c = 0;

char keymap[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0,
    ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, '7', '8', '9', '-', '4', '5', '6', '+', '1',
    '2', '3', '0', '.', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

char keymap_shift[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0,
    '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, '*', 0,
    ' ', 0,

    // resto preenchido com 0 (teclas não usadas / especiais)
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,'7','8','9','-','4','5','6','+','1',
    '2','3','0','.',0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};

void irq1_handler() {
    uint8_t scancode = inb(0x60);

    int released = scancode & 0x80;
    int key = scancode & 0x7F;

    if (key == 0x2A) lshift = !released;
    else if (key == 0x36) rshift = !released;

    shiftPressioned = lshift || rshift;

    if (!released) {
        char c;

        if (shiftPressioned)
            c = keymap_shift[key];
        else
            c = keymap[key];

        if (c != 0) {
            if (c == '\b') {
               com1_putc(c);
               com1_putc(' ');
               com1_putc(c);
               cursor_x -= 8;
               if (cursor_x <= 0) { cursor_x = 0; }
               fb_print_char(' ');
               cursor_x -= 8;
               if (cursor_x <= 0) { cursor_x = 0; }
            } else if (c != 0) {
               print_char(c);
            }
            last_c = c;
        }
    }

    outb(0x20, 0x20);
}
