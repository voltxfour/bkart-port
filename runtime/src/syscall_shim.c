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
    uint64_t sys_no = (code != 0u) ? (uint64_t)code : st->gpr[3];
    st->syscall_count += 1u;
    st->last_syscall = sys_no;

    switch (sys_no) {
        case 35u:
        case 60u:
        case 61u:
            st->known_syscalls += 1u;
            break;
        default:
            st->unknown_syscalls += 1u;
            break;
    }
}
