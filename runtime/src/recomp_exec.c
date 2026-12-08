#include <string.h>
#include "recomp_exec.h"

extern void recompiled_0x0010011c(r5900_state_t *st, uint8_t *ram);

int recomp_exec_from_entry(r5900_state_t *st, ee_mem_t *mem, uint32_t entry_addr, recomp_exec_result_t *out_res) {
    if (!st || !mem || !mem->ram || !out_res) {
        return -1;
    }
    memset(out_res, 0, sizeof(*out_res));
    st->pc = (uint64_t)entry_addr;
    out_res->entry_pc = entry_addr;

    /* Jalankan blok recompiled yang tersedia saat ini */
    recompiled_0x0010011c(st, mem->ram);
    out_res->executed_blocks += 1u;
    if (entry_addr == 0x0010011cu || entry_addr == 0x00100008u) {
        out_res->matched_recompiled_block = 1;
    }
    out_res->final_pc = (uint32_t)st->pc;
    return 0;
}
