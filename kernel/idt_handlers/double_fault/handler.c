#include "regs.h"
#include "print.h"

void double_fault_handler(generic_regs_t *regs) {
    int ring = regs->cs & 0x3;
    user_generic_regs_t *user_regs = 0;
    print("#DF: Double Fault!\n");
    if (regs == 0) {
        debug(regs);
    } else if (regs == 3) {
        user_regs = regs;
        debug_user(user_regs);
    }
}
