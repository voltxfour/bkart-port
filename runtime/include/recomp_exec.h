#ifndef RECOMP_EXEC_H
#define RECOMP_EXEC_H

#include <stdint.h>
#include "ee_memory.h"
#include "r5900_state.h"

typedef struct {
    uint32_t entry_pc;
    uint32_t final_pc;
    uint32_t executed_blocks;
    uint32_t executed_steps;
    int matched_recompiled_block;
} recomp_exec_result_t;

int recomp_exec_from_entry(r5900_state_t *st, ee_mem_t *mem, uint32_t entry_addr, recomp_exec_result_t *out_res);
int recomp_run_program(r5900_state_t *st, ee_mem_t *mem, uint32_t entry_addr, uint32_t max_steps, recomp_exec_result_t *out_res);

#endif
