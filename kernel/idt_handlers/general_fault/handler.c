#include "print.h"
#include "regs.h"

void general_fault_handler(gp_regs_t *regs) {
    int ring = regs->cs & 0x3;
    user_gp_regs_t *user_regs = 0;
    uint32_t err = regs->err_code;
    uint8_t external = (err >> 2) & 1;
    uint8_t type = err & 0x3;
    uint16_t index = err >> 3;
    print("#GP: General Protection Fault!\n");
    if (ring == 0) {
        debug_gp(regs);
    } else if (ring == 3) {
        user_regs = regs;
        debug_gp_user(user_regs);
    }
    print("Type: "); print_hex(type); print_char('\n');
    print("External: "); print_hex(external); print_char('\n');
    print("Index: "); print_hex(index); print_char('\n');
}
