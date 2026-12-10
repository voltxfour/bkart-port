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

    /* Catat ra & sp awal, lalu siapkan slot stack sebelum epilog 0x0010ab2c */
    uint32_t init_sp = rt.gpr[29];
    uint32_t init_ra = rt.gpr[31];
    printf("pre-mips: sp=0x%08x ra=0x%08x\n", init_sp, init_ra);

    /* Pada 0x0010ab2c, epilog memuat ra dari 0x70($sp) (saat sp=0x01dfff00 -> 0x01dfff70) */
    uint32_t stack_ret_slot = 0x01dfff70u;
    uint32_t caller_ret_addr = 0x001001a0u;
    if (rt.ee_mem && (size_t)stack_ret_slot + 4u <= rt.ee_mem_size) {
        rt.ee_mem[stack_ret_slot + 0] = (uint8_t)(caller_ret_addr & 0xFFu);
        rt.ee_mem[stack_ret_slot + 1] = (uint8_t)((caller_ret_addr >> 8) & 0xFFu);
        rt.ee_mem[stack_ret_slot + 2] = (uint8_t)((caller_ret_addr >> 16) & 0xFFu);
        rt.ee_mem[stack_ret_slot + 3] = (uint8_t)((caller_ret_addr >> 24) & 0xFFu);
    }
    dump_words(&rt, 0x01dfff60u, 8u);

    int rcmips = ps2_rt_step_mips(&rt, 65536u);
    dump_words(&rt, 0x0010ab20u, 8u);
    dump_words(&rt, 0x01dfff60u, 8u);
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
