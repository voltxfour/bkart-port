#include "ps2_sles51302_stubs.h"
#include <stdio.h>

static void dump_words(const ps2_runtime_ctx_t *rt, uint32_t start, uint32_t count) {
    printf("dump @0x%08x:", start);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t addr = start + i * 4u;
        printf(" [%08x]=%08x", addr, ps2_rt_read_u32(rt, addr));
    }
    printf("\n");
}

int main(void) {
    ps2_runtime_ctx_t rt;
    if (ps2_rt_init(&rt, 32u * 1024u * 1024u, "extracted_bkart") != 0) {
        fprintf(stderr, "Failed to init ps2 runtime\n");
        return 1;
    }

    int rc0 = ps2_rt_load_seg0(&rt, "cdrom0:\\SLES_513.02;1");

    uint32_t init_sp = rt.gpr[29];
    uint32_t init_ra = rt.gpr[31];
    printf("pre-mips: sp=0x%08x ra=0x%08x\n", init_sp, init_ra);

    uint32_t ret_slot_90 = 0x01dfff90u;
    uint32_t caller_ret_addr = 0x001001a0u;
    if (rt.ee_mem && (size_t)ret_slot_90 + 4u <= rt.ee_mem_size) {
        rt.ee_mem[ret_slot_90 + 0] = (uint8_t)(caller_ret_addr & 0xFFu);
        rt.ee_mem[ret_slot_90 + 1] = (uint8_t)((caller_ret_addr >> 8) & 0xFFu);
        rt.ee_mem[ret_slot_90 + 2] = (uint8_t)((caller_ret_addr >> 16) & 0xFFu);
        rt.ee_mem[ret_slot_90 + 3] = (uint8_t)((caller_ret_addr >> 24) & 0xFFu);
    }
    dump_words(&rt, 0x01dfff80u, 8u);

    int rcmips = 0;
    uint32_t prev_slot90 = ps2_rt_read_u32(&rt, ret_slot_90);
    int seen_ab80 = 0;
    uint32_t post_ab80_logs = 0u;

    for (uint32_t step = 0u; step < 65536u; step++) {
        uint32_t cur_pc = rt.pc;
        uint32_t cur_slot90 = ps2_rt_read_u32(&rt, ret_slot_90);
        if (cur_slot90 != prev_slot90) {
            printf("slot90-change @step=%u pc=0x%08x: [01dfff90] 0x%08x -> 0x%08x sp=0x%08x ra=0x%08x\n",
                   step, cur_pc, prev_slot90, cur_slot90, rt.gpr[29], rt.gpr[31]);
            prev_slot90 = cur_slot90;
        }
        if (cur_pc == 0x0010ab2cu || cur_pc == 0x0010ab40u || cur_pc == 0x0010ab80u) {
            printf("before-insn @pc=0x%08x (step=%u): sp=0x%08x ra=0x%08x [01dfff90]=0x%08x\n",
                   cur_pc, step, rt.gpr[29], rt.gpr[31], cur_slot90);
        }
        if (cur_pc == 0x0010ab80u) {
            seen_ab80 = 1;
        }
        rcmips = ps2_rt_step_mips(&rt, 1u);
        if (cur_pc == 0x0010ab2cu || cur_pc == 0x0010ab40u || (seen_ab80 && post_ab80_logs < 32u)) {
            printf("after-insn  @pc=0x%08x -> next_pc=0x%08x: sp=0x%08x ra=0x%08x [01dfff90]=0x%08x\n",
                   cur_pc, rt.pc, rt.gpr[29], rt.gpr[31], ps2_rt_read_u32(&rt, ret_slot_90));
            if (seen_ab80) {
                post_ab80_logs++;
            }
        }
        if (rcmips != 0 || rt.pc == 0u || rt.pc < ADDR_SEG0_VADDR ||
            rt.pc >= ADDR_SEG0_VADDR + ADDR_SEG0_FILESZ) {
            break;
        }
    }

    dump_words(&rt, 0x0010ab20u, 8u);
    dump_words(&rt, 0x01dfff80u, 8u);
    printf("regs: v0=0x%08x s0=0x%08x s1=0x%08x s2=0x%08x s3=0x%08x sp=0x%08x ra=0x%08x\n",
           rt.gpr[2], rt.gpr[16], rt.gpr[17], rt.gpr[18], rt.gpr[19], rt.gpr[29], rt.gpr[31]);

    int rcp0 = ps2_rt_present_logo_frame(&rt, 0u);
    ps2_rt_set_pad_buttons(&rt, PS2_PAD_START);
    int rcm = ps2_rt_step_menu(&rt);
    int rcg = ps2_rt_enter_gameplay(&rt);
    ps2_rt_set_pad_buttons(&rt, PS2_PAD_CROSS);
    for (int i = 0; i < 3; i++) {
        ps2_rt_step_gameplay(&rt);
    }

    printf("seg0=%d mips=%d(steps=%u pc=0x%08x br=%u last=0x%08x sys=%u hooks=%u gs=%u) logo=%d menu=%d game=%d ticks=%u pos_x=%d\n",
           rc0, rcmips, rt.mips_steps, rt.pc, rt.branch_count, rt.last_branch_target,
           rt.syscall_count, rt.hook_hits, rt.gs_writes, rcp0, rcm, rcg, rt.game_ticks, rt.kart_pos_x);

    ps2_rt_shutdown(&rt);
    return (rc0 == 0 && rcmips == 0 && rcp0 == 0 && rcm == 0 && rcg == 0 &&
            rt.mips_steps > 0u && rt.game_ticks == 3u) ? 0 : 1;
}
