#include <stdint.h>
#include "r5900_state.h"
#include "ee_memory.h"
#include "syscall_shim.h"

void recompiled_0x0010011c(r5900_state_t *st, uint8_t *ram) {
    (void)ram;
    /* 0x0010011c */ st->gpr[2] = (uint64_t)((int32_t)(0x0027u << 16));
    /* 0x00100120 */ st->gpr[3] = (uint64_t)((int32_t)(0x002cu << 16));
    /* 0x00100124 */ st->gpr[2] = (uint64_t)((int32_t)st->gpr[2] + 29952);
    /* 0x00100128 */ st->gpr[3] = (uint64_t)((int32_t)st->gpr[3] + 8832);
    /* 0x0010012c */ r5900_trap_unverified(st, 0x0010012cu, 0x7c400000u); /* .word 0x7c400000 ; unverified_r5900 op=31 */
    /* 0x00100130 */ /* nop */
    /* 0x00100134 */ st->gpr[1] = (uint64_t)(((uint32_t)st->gpr[2] < (uint32_t)st->gpr[3]) ? 1u : 0u); /* lifted: sltu at, v0, v1 */
    /* 0x00100138 */ /* nop */
    /* 0x0010013c */ /* nop */
    /* 0x00100140 */ /* lifted: bne at, zero, 0x0010012c */
    /* delay slot follows on next word */
    /* 0x00100144 */ st->gpr[2] = (uint64_t)((int32_t)st->gpr[2] + 16);
    /* 0x00100148 */ st->gpr[4] = (uint64_t)((int32_t)(0x0028u << 16));
    /* 0x0010014c */ st->gpr[5] = (uint64_t)((int32_t)(0x0000u << 16));
    /* 0x00100150 */ st->gpr[6] = (uint64_t)((int32_t)(0x0010u << 16));
    /* 0x00100154 */ st->gpr[7] = (uint64_t)((int32_t)(0x0027u << 16));
    /* 0x00100158 */ st->gpr[8] = (uint64_t)((int32_t)(0x0010u << 16));
    /* 0x0010015c */ st->gpr[4] = (uint64_t)((int32_t)st->gpr[4] + -6544);
    /* 0x00100160 */ st->gpr[5] = (uint64_t)((int32_t)st->gpr[5] + -1);
    /* 0x00100164 */ st->gpr[6] = (uint64_t)((int32_t)st->gpr[6] + 0);
    /* 0x00100168 */ st->gpr[7] = (uint64_t)((int32_t)st->gpr[7] + 31872);
    /* 0x0010016c */ st->gpr[8] = (uint64_t)((int32_t)st->gpr[8] + 464);
    /* 0x00100170 */ st->gpr[28] = st->gpr[4] | st->gpr[0]; /* lifted: or gp, a0, zero */
    /* 0x00100174 */ st->gpr[3] = (int64_t)(60);
    /* 0x00100178 */ r5900_handle_syscall(st, 0x0u); /* lifted: syscall 0x0 */
    /* 0x0010017c */ st->gpr[29] = st->gpr[2] | st->gpr[0]; /* lifted: or sp, v0, zero */
    /* 0x00100180 */ st->gpr[4] = (uint64_t)((int32_t)(0x002cu << 16));
    /* 0x00100184 */ st->gpr[5] = (uint64_t)((int32_t)(0x0000u << 16));
    /* 0x00100188 */ st->gpr[4] = (uint64_t)((int32_t)st->gpr[4] + 8832);
    /* 0x0010018c */ st->gpr[5] = (uint64_t)((int32_t)st->gpr[5] + -1);
    /* 0x00100190 */ st->gpr[3] = (int64_t)(61);
    /* 0x00100194 */ r5900_handle_syscall(st, 0x0u); /* lifted: syscall 0x0 */
    /* 0x00100198 */ st->gpr[31] = (uint64_t)(0x001001a0u); /* lifted: jal 0x0010ab68 */
    /* delay slot follows on next word */
    /* 0x0010019c */ /* nop */
    /* 0x001001a0 */ st->gpr[31] = (uint64_t)(0x001001a8u); /* lifted: jal 0x00101f20 */
    /* delay slot follows on next word */
    /* 0x001001a4 */ st->gpr[4] = st->gpr[0] | st->gpr[0]; /* lifted: or a0, zero, zero */
    /* 0x001001a8 */ r5900_trap_unverified(st, 0x001001a8u, 0x42000038u); /* .word 0x42000038 ; unverified_r5900 op=16 */
    /* 0x001001ac */ st->gpr[2] = (uint64_t)((int32_t)(0x0027u << 16));
    /* 0x001001b0 */ st->gpr[2] = (uint64_t)((int32_t)st->gpr[2] + 31872);
    /* 0x001001b4 */ st->gpr[4] = (uint64_t)(int64_t)(int32_t)ee_buf_read32(ram, (uint32_t)(st->gpr[2] + (0)));
    /* 0x001001b8 */ st->gpr[31] = (uint64_t)(0x001001c0u); /* lifted: jal 0x00119550 */
    /* delay slot follows on next word */
    /* 0x001001bc */ st->gpr[5] = (uint64_t)((int32_t)st->gpr[2] + 4);
    /* 0x001001c0 */ st->pc = 0x0010af50u; /* lifted: j 0x0010af50 */
    /* delay slot follows on next word */
    /* 0x001001c4 */ st->gpr[4] = st->gpr[2] | st->gpr[0]; /* lifted: or a0, v0, zero */
    /* 0x001001c8 */ st->pc = 0x0010af50u; /* lifted: j 0x0010af50 */
    /* delay slot follows on next word */
    /* 0x001001cc */ st->gpr[4] = st->gpr[0] | st->gpr[0]; /* lifted: or a0, zero, zero */
    /* 0x001001d0 */ st->gpr[3] = (int64_t)(35);
    /* 0x001001d4 */ r5900_handle_syscall(st, 0x0u); /* lifted: syscall 0x0 */
    /* 0x001001d8 */ /* nop */
    /* 0x001001dc */ /* nop */
}
