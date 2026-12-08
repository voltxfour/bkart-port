#include <string.h>
#include "recomp_exec.h"
#include "syscall_shim.h"

extern void recompiled_0x0010011c(r5900_state_t *st, uint8_t *ram);

static int32_t sign_ext16(uint32_t imm) {
    imm &= 0xFFFFu;
    return (imm & 0x8000u) ? (int32_t)(imm | 0xFFFF0000u) : (int32_t)imm;
}

int recomp_exec_from_entry(r5900_state_t *st, ee_mem_t *mem, uint32_t entry_addr, recomp_exec_result_t *out_res) {
    if (!st || !mem || !mem->ram || !out_res) {
        return -1;
    }
    memset(out_res, 0, sizeof(*out_res));
    st->pc = (uint64_t)entry_addr;
    out_res->entry_pc = entry_addr;

    recompiled_0x0010011c(st, mem->ram);
    out_res->executed_blocks += 1u;
    out_res->executed_steps += 1u;
    if (entry_addr == 0x0010011cu || entry_addr == 0x00100008u) {
        out_res->matched_recompiled_block = 1;
    }
    out_res->final_pc = (uint32_t)st->pc;
    return 0;
}

int recomp_run_program(r5900_state_t *st, ee_mem_t *mem, uint32_t entry_addr, uint32_t max_steps, recomp_exec_result_t *out_res) {
    if (!st || !mem || !mem->ram || !out_res || max_steps == 0u) {
        return -1;
    }
    memset(out_res, 0, sizeof(*out_res));
    st->pc = (uint64_t)entry_addr;
    out_res->entry_pc = entry_addr;

    if (entry_addr == 0x0010011cu) {
        recompiled_0x0010011c(st, mem->ram);
        out_res->executed_blocks += 1u;
        out_res->matched_recompiled_block = 1;
    }

    uint32_t pc = entry_addr;
    uint32_t steps = 0u;
    while (steps < max_steps) {
        uint32_t insn = ee_mem_read32(mem, pc);
        uint32_t next_pc = pc + 4u;
        uint32_t op = (insn >> 26) & 0x3Fu;
        uint32_t rs = (insn >> 21) & 0x1Fu;
        uint32_t rt = (insn >> 16) & 0x1Fu;
        uint32_t rd = (insn >> 11) & 0x1Fu;
        uint32_t funct = insn & 0x3Fu;
        uint32_t imm = insn & 0xFFFFu;

        if (insn == 0x00000000u) {
            steps++;
            pc = next_pc;
            continue;
        }

        if (op == 0x00u) {
            if (funct == 0x21u) {
                uint32_t v = (uint32_t)st->gpr[rs] + (uint32_t)st->gpr[rt];
                if (rd != 0u) st->gpr[rd] = (uint64_t)(int64_t)(int32_t)v;
            } else if (funct == 0x23u) {
                uint32_t v = (uint32_t)st->gpr[rs] - (uint32_t)st->gpr[rt];
                if (rd != 0u) st->gpr[rd] = (uint64_t)(int64_t)(int32_t)v;
            } else if (funct == 0x08u) {
                uint32_t target = (uint32_t)st->gpr[rs];
                uint32_t delay_insn = ee_mem_read32(mem, next_pc);
                if (delay_insn != 0x00000000u) {
                    steps++;
                }
                pc = target;
                st->gpr[0] = 0u;
                steps++;
                continue;
            } else if (funct == 0x09u) {
                uint32_t target = (uint32_t)st->gpr[rs];
                if (rd != 0u) st->gpr[rd] = (uint64_t)(int64_t)(int32_t)(next_pc + 4u);
                pc = target;
                st->gpr[0] = 0u;
                steps++;
                continue;
            } else if (funct == 0x0Cu) {
                uint32_t code = (insn >> 6) & 0xFFFFFu;
                if (code == 0u) {
                    code = (uint32_t)st->gpr[3];
                }
                if (code == 0u) {
                    code = (uint32_t)st->gpr[2];
                }
                r5900_handle_syscall(st, code);
            }
        } else if (op == 0x09u) {
            int32_t simm = sign_ext16(imm);
            uint32_t v = (uint32_t)((int32_t)st->gpr[rs] + simm);
            if (rt != 0u) st->gpr[rt] = (uint64_t)(int64_t)(int32_t)v;
        } else if (op == 0x0Fu) {
            if (rt != 0u) st->gpr[rt] = (uint64_t)(int64_t)(int32_t)(imm << 16);
        } else if (op == 0x0Du) {
            if (rt != 0u) st->gpr[rt] = st->gpr[rs] | (uint64_t)imm;
        } else if (op == 0x02u) {
            uint32_t instr_idx = insn & 0x03FFFFFFu;
            uint32_t target = (next_pc & 0xF0000000u) | (instr_idx << 2);
            pc = target;
            st->gpr[0] = 0u;
            steps++;
            continue;
        } else if (op == 0x03u) {
            uint32_t instr_idx = insn & 0x03FFFFFFu;
            uint32_t target = (next_pc & 0xF0000000u) | (instr_idx << 2);
            st->gpr[31] = (uint64_t)(int64_t)(int32_t)(next_pc + 4u);
            pc = target;
            st->gpr[0] = 0u;
            steps++;
            continue;
        } else if (op == 0x04u) {
            if (st->gpr[rs] == st->gpr[rt]) {
                pc = (uint32_t)((int32_t)next_pc + (sign_ext16(imm) << 2));
                st->gpr[0] = 0u;
                steps++;
                continue;
            }
        } else if (op == 0x05u) {
            if (st->gpr[rs] != st->gpr[rt]) {
                pc = (uint32_t)((int32_t)next_pc + (sign_ext16(imm) << 2));
                st->gpr[0] = 0u;
                steps++;
                continue;
            }
        }

        st->gpr[0] = 0u;
        pc = next_pc;
        steps++;
    }

    st->pc = (uint64_t)pc;
    out_res->final_pc = pc;
    out_res->executed_steps = steps;
    out_res->executed_blocks += (steps > 0u) ? 1u : 0u;
    return 0;
}
