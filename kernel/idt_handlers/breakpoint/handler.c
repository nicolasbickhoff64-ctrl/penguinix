#include "print.h"
#include "regs.h"

void breakpoint_handler(generic_regs_t *regs) {
    int ring = regs->cs & 0x3;
    user_generic_regs_t *user_regs = 0;
    print("#BP: Breakpoint!\n");
    if (ring == 0) {
        debug(regs);
    } else if (ring == 3) {
        user_regs = regs;
        debug_user(user_regs);
    }
}
