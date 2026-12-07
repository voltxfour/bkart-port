#ifndef SYSCALL_SHIM_H
#define SYSCALL_SHIM_H

#include <stdint.h>
#include "r5900_state.h"

void r5900_trap_unverified(r5900_state_t *st, uint32_t pc, uint32_t word);
void r5900_handle_syscall(r5900_state_t *st, uint32_t code);

#endif
