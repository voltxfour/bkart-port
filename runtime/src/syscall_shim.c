#include "syscall_shim.h"

static uint64_t s_heap_top = 0x00400000ull;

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
            st->known_syscalls += 1u;
            st->gpr[2] = 0ull;
            break;
        case 60u:
            st->known_syscalls += 1u;
            if (st->gpr[4] != 0ull) {
                s_heap_top = st->gpr[4];
            }
            st->gpr[2] = s_heap_top;
            break;
        case 61u:
            st->known_syscalls += 1u;
            if (st->gpr[4] != 0ull) {
                s_heap_top = st->gpr[4];
            }
            st->gpr[2] = s_heap_top;
            break;
        default:
            st->unknown_syscalls += 1u;
            break;
    }
}
