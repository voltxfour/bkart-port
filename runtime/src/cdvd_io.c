#include <string.h>
#include "cdvd_io.h"

int cdvd_open(cdvd_disc_t *disc, const char *iso_path) {
    if (!disc || !iso_path || iso_path[0] == '\0') {
        return -1;
    }
    memset(disc, 0, sizeof(*disc));
    FILE *fp = fopen(iso_path, "rb");
    if (!fp) {
        return -1;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return -1;
    }
    long sz = ftell(fp);
    if (sz <= 0) {
        fclose(fp);
        return -1;
    }
    rewind(fp);
    disc->fp = fp;
    disc->file_size = (uint64_t)sz;
    disc->sector_count = (uint32_t)(disc->file_size / CDVD_SECTOR_SIZE);
    return 0;
}

void cdvd_close(cdvd_disc_t *disc) {
    if (!disc) {
        return;
    }
    if (disc->fp) {
        fclose(disc->fp);
        disc->fp = NULL;
    }
    disc->file_size = 0u;
    disc->sector_count = 0u;
}

int cdvd_read_sectors(cdvd_disc_t *disc, uint32_t lsn, uint32_t count, void *dst) {
    if (!disc || !disc->fp || !dst || count == 0u) {
        return -1;
    }
    uint64_t offset = (uint64_t)lsn * CDVD_SECTOR_SIZE;
    uint64_t bytes = (uint64_t)count * CDVD_SECTOR_SIZE;
    if (offset + bytes > disc->file_size) {
        return -1;
    }
    if (fseek(disc->fp, (long)offset, SEEK_SET) != 0) {
        return -1;
    }
    size_t read_bytes = fread(dst, 1u, (size_t)bytes, disc->fp);
    if (read_bytes != (size_t)bytes) {
        return -1;
    }
    return 0;
}
