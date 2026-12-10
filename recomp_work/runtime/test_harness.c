#include "ps2_sles51302_stubs.h"
#include <stdio.h>

int main(void) {
    ps2_runtime_ctx_t rt;
    if (ps2_rt_init(&rt, 32u * 1024u * 1024u, "extracted_bkart") != 0) {
        fprintf(stderr, "Failed to init ps2 runtime\n");
        return 1;
    }

    int rc = ps2_rt_load_seg0(&rt, "cdrom0:\\SLES_513.02;1");
    ps2_rt_gs_write64(&rt, 0x1000u, 0x0000000000000101ull);
    long logo_sz = ps2_rt_file_size(&rt, "cdrom0:\\LOGO.DSI;1");

    printf("load_seg0=%d disp=%ux%u gs_writes=%u logo_dsi_size=%ld\n",
           rc, rt.disp_width, rt.disp_height, rt.gs_writes, logo_sz);

    ps2_rt_shutdown(&rt);
    return (rc == 0 && rt.gs_writes == 1u) ? 0 : 1;
}
