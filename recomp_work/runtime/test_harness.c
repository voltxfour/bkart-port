#include "ps2_sles51302_stubs.h"
#include <stdio.h>

int main(void) {
    ps2_runtime_ctx_t rt;
    if (ps2_rt_init(&rt, 32u * 1024u * 1024u, "extracted_bkart") != 0) {
        fprintf(stderr, "Failed to init ps2 runtime\n");
        return 1;
    }

    int rc = ps2_rt_load_seg0(&rt, "cdrom0:\\SLES_513.02;1");
    uint32_t entry_w = ps2_rt_read_u32(&rt, ADDR_ENTRY_POINT);
    uint32_t smflg = ps2_rt_mmio_read_u32(&rt, MMIO_SBUS_SMFLG);
    int32_t s_intc = ps2_rt_syscall(&rt, 116u);
    int32_t s_addh = ps2_rt_syscall(&rt, 90u);

    printf("load_seg0=%d entry=0x%08x smflg=0x%08x sys116=%d sys90=%d count=%u\n",
           rc, entry_w, smflg, s_intc, s_addh, rt.syscall_count);

    ps2_rt_shutdown(&rt);
    return (rc == 0 && entry_w != 0u && smflg == 0x0100u) ? 0 : 1;
}
