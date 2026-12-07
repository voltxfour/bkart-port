#include <stdlib.h>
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

static uint32_t cdvd_le32(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static int cdvd_name_match(const char *id, size_t id_len, const char *target) {
    size_t clean_len = id_len;
    for (size_t i = 0; i < id_len; i++) {
        if (id[i] == ';') {
            clean_len = i;
            break;
        }
    }
    if (clean_len > 0 && id[clean_len - 1] == '.') {
        clean_len--;
    }
    size_t tlen = strlen(target);
    if (clean_len != tlen) {
        return 0;
    }
    for (size_t i = 0; i < tlen; i++) {
        char a = id[i];
        char b = target[i];
        if (a >= 'a' && a <= 'z') a = (char)(a - 'a' + 'A');
        if (b >= 'a' && b <= 'z') b = (char)(b - 'a' + 'A');
        if (a != b) {
            return 0;
        }
    }
    return 1;
}

int cdvd_find_root_entry(cdvd_disc_t *disc, const char *name, uint32_t *out_lsn, uint32_t *out_size) {
    if (!disc || !disc->fp || !name || !out_lsn || !out_size) {
        return -1;
    }
    uint8_t pvd[CDVD_SECTOR_SIZE];
    if (cdvd_read_sectors(disc, 16u, 1u, pvd) != 0) {
        return -1;
    }
    if (pvd[0] != 1u || memcmp(pvd + 1, "CD001", 5) != 0) {
        return -1;
    }
    const uint8_t *root_rec = pvd + 156;
    uint32_t dir_lsn = cdvd_le32(root_rec + 2);
    uint32_t dir_size = cdvd_le32(root_rec + 10);
    if (dir_lsn == 0u || dir_size == 0u) {
        return -1;
    }

    uint8_t sec[CDVD_SECTOR_SIZE];
    for (uint32_t off = 0u; off < dir_size; off += CDVD_SECTOR_SIZE) {
        uint32_t cur_lsn = dir_lsn + (off / CDVD_SECTOR_SIZE);
        if (cdvd_read_sectors(disc, cur_lsn, 1u, sec) != 0) {
            return -1;
        }
        uint32_t i = 0u;
        while (i < CDVD_SECTOR_SIZE) {
            uint8_t rec_len = sec[i];
            if (rec_len == 0u) {
                break;
            }
            if (i + rec_len > CDVD_SECTOR_SIZE || rec_len < 34u) {
                break;
            }
            const uint8_t *r = sec + i;
            uint8_t name_len = r[32];
            if (33u + name_len <= rec_len) {
                const char *id = (const char *)(r + 33);
                if (cdvd_name_match(id, name_len, name)) {
                    *out_lsn = cdvd_le32(r + 2);
                    *out_size = cdvd_le32(r + 10);
                    return 0;
                }
            }
            i += rec_len;
        }
    }
    return -1;
}

int cdvd_read_file(cdvd_disc_t *disc, const char *name, uint8_t *dst, size_t dst_cap, uint32_t *out_size) {
    if (!disc || !disc->fp || !name || !dst || dst_cap == 0u) {
        return -1;
    }
    uint32_t lsn = 0u;
    uint32_t sz = 0u;
    if (cdvd_find_root_entry(disc, name, &lsn, &sz) != 0) {
        return -1;
    }
    if ((size_t)sz > dst_cap) {
        return -1;
    }
    if (sz == 0u) {
        if (out_size) *out_size = 0u;
        return 0;
    }
    uint32_t sectors_needed = (sz + CDVD_SECTOR_SIZE - 1u) / CDVD_SECTOR_SIZE;
    uint8_t *tmp = (uint8_t *)malloc((size_t)sectors_needed * CDVD_SECTOR_SIZE);
    if (!tmp) {
        return -1;
    }
    if (cdvd_read_sectors(disc, lsn, sectors_needed, tmp) != 0) {
        free(tmp);
        return -1;
    }
    memcpy(dst, tmp, (size_t)sz);
    free(tmp);
    if (out_size) {
        *out_size = sz;
    }
    return 0;
}
