#include "ps2_sles51302_stubs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int ps2_rt_init(ps2_runtime_ctx_t *ctx, size_t ram_bytes, const char *disc_root_dir) {
    if (!ctx) return -1;
    memset(ctx, 0, sizeof(*ctx));
    if (ram_bytes == 0) {
        ram_bytes = 32u * 1024u * 1024u; /* 32 MB EE RAM */
    }
    ctx->ee_mem = (uint8_t *)calloc(1, ram_bytes);
    if (!ctx->ee_mem) return -2;
    ctx->ee_mem_size = ram_bytes;
    ctx->disc_root_dir = disc_root_dir ? disc_root_dir : "./extracted_bkart";
    return 0;
}

void ps2_rt_shutdown(ps2_runtime_ctx_t *ctx) {
    if (!ctx) return;
    free(ctx->ee_mem);
    ctx->ee_mem = NULL;
    ctx->ee_mem_size = 0;
}

/* Normalisasi path PS2 (mis. cdrom0:\PATH\FILE.BIN;1 atau /path) ke direktori ekstrak host */
int ps2_rt_resolve_host_path(const ps2_runtime_ctx_t *ctx, const char *ps2_path, char *out_buf, size_t out_sz) {
    const char *p = ps2_path;
    if (!ctx || !ps2_path || !out_buf || out_sz == 0) return -1;

    const char *colon = strchr(p, ':');
    if (colon) {
        p = colon + 1;
    }
    while (*p == '/' || *p == '\\') {
        p++;
    }

    char rel[512];
    size_t idx = 0;
    while (*p && idx + 1 < sizeof(rel)) {
        char c = *p++;
        if (c == ';') break; /* buang versi ISO9660 seperti ;1 */
        if (c == '\\') c = '/';
        rel[idx++] = c;
    }
    rel[idx] = '\0';

    int n = snprintf(out_buf, out_sz, "%s/%s", ctx->disc_root_dir, rel);
    return (n > 0 && (size_t)n < out_sz) ? 0 : -2;
}

void ps2_rt_syscall(ps2_runtime_ctx_t *ctx, uint32_t sys_code) {
    (void)ctx;
    /* Placeholder syscall handler: catat kode syscall yang dipanggil saat boot/loop */
    fprintf(stderr, "[ps2_rt] syscall code=%u (0x%x)\n", sys_code, sys_code);
}
