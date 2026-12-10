#include "ps2_sles51302_stubs.h"
#include <stdio.h>

int main(void) {
    ps2_runtime_ctx_t rt;
    if (ps2_rt_init(&rt, 32u * 1024u * 1024u, "extracted_bkart") != 0) {
        fprintf(stderr, "Failed to init ps2 runtime\n");
        return 1;
    }

    int rc0 = ps2_rt_load_seg0(&rt, "cdrom0:\\SLES_513.02;1");
    int rcl = ps2_rt_load_logo_header(&rt, "cdrom0:\\LOGO.DSI;1");
    ps2_rt_gs_write64(&rt, 0x1000u, 0x0000000000000101ull);

    printf("seg0=%d logo=%d bytes=%ld u32[0..1]=0x%08x,0x%08x disp=%ux%u\n",
           rc0, rcl, rt.logo_total_bytes, rt.logo_u32_0, rt.logo_u32_1,
           rt.disp_width, rt.disp_height);

    ps2_rt_shutdown(&rt);
    return (rc0 == 0 && rcl == 0 && rt.logo_u32_0 == 2u) ? 0 : 1;
}
