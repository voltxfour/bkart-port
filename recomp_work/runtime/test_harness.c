#include "ps2_sles51302_stubs.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    ps2_runtime_ctx_t rt;
    if (ps2_rt_init(&rt, 16u * 1024u * 1024u, "extracted_bkart") != 0) {
        fprintf(stderr, "Failed to init ps2 runtime\n");
        return 1;
    }

    const char *main_elf = "cdrom0:\\SLES_513.02;1";
    long sz = ps2_rt_file_size(&rt, main_elf);
    uint8_t magic[4] = {0};
    size_t nr = ps2_rt_read_file_at(&rt, main_elf, 0, magic, sizeof(magic));
    printf("File %s -> size=%ld, read=%zu, magic=%02x %02x %02x %02x\n",
           main_elf, sz, nr, magic[0], magic[1], magic[2], magic[3]);

    ps2_rt_shutdown(&rt);
    return 0;
}
