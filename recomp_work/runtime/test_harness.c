#include "ps2_sles51302_stubs.h"
#include <stdio.h>

int main(void) {
    ps2_runtime_ctx_t rt;
    if (ps2_rt_init(&rt, 32u * 1024u * 1024u, "extracted_bkart") != 0) {
        fprintf(stderr, "Failed to init ps2 runtime\n");
        return 1;
    }

    int rc0 = ps2_rt_load_seg0(&rt, "cdrom0:\\SLES_513.02;1");
    int rcp0 = ps2_rt_present_logo_frame(&rt, 0u);
    int rcp1 = ps2_rt_present_logo_frame(&rt, 1u);

    ps2_rt_set_pad_buttons(&rt, PS2_PAD_START);
    int rcm = ps2_rt_step_menu(&rt);

    int rcg = ps2_rt_enter_gameplay(&rt);
    ps2_rt_set_pad_buttons(&rt, PS2_PAD_CROSS);
    for (int i = 0; i < 3; i++) {
        ps2_rt_step_gameplay(&rt);
    }

    printf("seg0=%d logo=(%d,%d) menu=%d game=%d state=%d ticks=%u pos_x=%d frames=%u\n",
           rc0, rcp0, rcp1, rcm, rcg, (int)rt.state, rt.game_ticks, rt.kart_pos_x, rt.frame_count);

    ps2_rt_shutdown(&rt);
    return (rc0 == 0 && rcp0 == 0 && rcp1 == 0 && rcm == 0 && rcg == 0 &&
            rt.state == RT_STATE_GAMEPLAY && rt.game_ticks == 3u && rt.kart_pos_x == 12) ? 0 : 1;
}
