#include <string.h>
#include "r5900_state.h"

void r5900_state_reset(r5900_state_t *st, uint32_t entry_pc) {
    if (!st) return;
    memset(st, 0, sizeof(*st));
    st->pc = entry_pc;
}
