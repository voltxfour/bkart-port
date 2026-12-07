#include "syscall_shim.h"

void r5900_trap_unverified(r5900_state_t *st, uint32_t pc, uint32_t word) {
    (void)pc;
    (void)word;
    if (st) {
        st->unverified_traps += 1u;
    }
}

void r5900_handle_syscall(r5900_state_t *st, uint32_t code) {
    (void)st;
    (void)code;
}
