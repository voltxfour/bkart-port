#ifndef R5900_STATE_H
#define R5900_STATE_H

#include <stdint.h>

typedef struct {
    uint64_t gpr[32];
    uint64_t hi;
    uint64_t lo;
    float fpr[32];
    uint32_t pc;
    uint32_t branch_target;
    uint8_t pending_branch;
    uint64_t unverified_traps;
    uint64_t syscall_count;
    uint64_t last_syscall;
    uint64_t known_syscalls;
    uint64_t unknown_syscalls;
} r5900_state_t;

void r5900_state_reset(r5900_state_t *st, uint32_t entry_pc);

#endif
