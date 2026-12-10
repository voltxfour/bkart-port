#include "ps2_sles51302_stubs.h"
#include <stdio.h>

int main(void) {
    ps2_runtime_ctx_t rt;
    if (ps2_rt_init(&rt, 32u * 1024u * 1024u, "extracted_bkart") != 0) {
        fprintf(stderr, "Failed to init ps2 runtime\n");
        return 1;
    }

    int rc0 = ps2_rt_load_seg0(&rt, "cdrom0:\\SLES_513.02;1");
    int rcp = ps2_rt_present_logo_frame(&rt, 0u);

    printf("seg0=%d logo_frame=%d chunk=%u frames=%u gs_writes=%u disp=%ux%u\n",
           rc0, rcp, rt.logo_active_chunk, rt.frame_count, rt.gs_writes,
           rt.disp_width, rt.disp_height);

    ps2_rt_shutdown(&rt);
    return (rc0 == 0 && rcp == 0 && rt.frame_count == 1u) ? 0 : 1;
}
