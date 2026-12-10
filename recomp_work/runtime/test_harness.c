#include "ps2_sles51302_stubs.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    ps2_runtime_ctx_t rt;
    if (ps2_rt_init(&rt, 16u * 1024u * 1024u, "extracted_bkart") != 0) {
        fprintf(stderr, "Failed to init ps2 runtime\n");
        return 1;
    }

    char resolved[512];
    const char *samples[] = {
        "cdrom0:\\SLES_513.02;1",
        "cdrom0:/IOP/SIO2MAN.IRX;1",
        "\\DATA\\TRACK01.BIN;1"
    };

    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        if (ps2_rt_resolve_host_path(&rt, samples[i], resolved, sizeof(resolved)) == 0) {
            printf("PS2: %-28s -> HOST: %s\n", samples[i], resolved);
        }
    }

    ps2_rt_syscall(&rt, 116u);
    ps2_rt_syscall(&rt, 35u);

    ps2_rt_shutdown(&rt);
    return 0;
}
