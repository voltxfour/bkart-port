#include "syscall_shim.h"

void r5900_trap_unverified(r5900_state_t *st, uint32_t pc, uint32_t word) {
    (void)pc;
    (void)word;
    if (st) {
        st->unverified_traps += 1u;
    }
}

void r5900_handle_syscall(r5900_state_t *st, uint32_t code) {
    if (!st) {
        return;
    }
    st->syscall_count += 1u;
    if (code != 0u) {
        st->last_syscall = (uint64_t)code;
    } else {
        st->last_syscall = st->gpr[3];
    }
}
