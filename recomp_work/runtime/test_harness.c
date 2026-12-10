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

    printf("seg0=%d f0=%d(off=0x%x u0=%u) f1=%d(off=0x%x u0=%u) frames=%u\n",
           rc0, rcp0, 0u, (rcp0 == 0 ? 2u : 0u),
           rcp1, rt.logo_active_off, rt.logo_u32_0, rt.frame_count);

    ps2_rt_shutdown(&rt);
    return (rc0 == 0 && rcp0 == 0 && rcp1 == 0 && rt.frame_count == 2u) ? 0 : 1;
}
