#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <zlib.h>
#include "cdvd_io.h"

static uint32_t cdvd_le32(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint64_t cdvd_le64(const uint8_t *p) {
    return (uint64_t)cdvd_le32(p) | ((uint64_t)cdvd_le32(p + 4) << 32);
}

static int cdvd_try_init_cso(cdvd_disc_t *disc) {
    if (disc->file_size < 24ull) {
        return 0;
    }
    uint8_t hdr[24];
    if (fseek(disc->fp, 0, SEEK_SET) != 0 || fread(hdr, 1u, sizeof(hdr), disc->fp) != sizeof(hdr)) {
        rewind(disc->fp);
        return 0;
    }
    if (memcmp(hdr, "CISO", 4) != 0) {
        rewind(disc->fp);
        return 0;
    }
    uint64_t total_bytes = cdvd_le64(hdr + 8);
    uint32_t block_size = cdvd_le32(hdr + 16);
    uint8_t align = hdr[20];
    if (total_bytes == 0ull || block_size == 0u || (block_size % CDVD_SECTOR_SIZE) != 0u) {
        rewind(disc->fp);
        return 0;
    }
    size_t num_blocks = (size_t)((total_bytes + block_size - 1ull) / block_size);
    size_t idx_entries = num_blocks + 1u;
    uint32_t *idx = (uint32_t *)malloc(idx_entries * sizeof(uint32_t));
    if (!idx) {
        rewind(disc->fp);
        return 0;
    }
    if (fseek(disc->fp, 24, SEEK_SET) != 0 ||
        fread(idx, sizeof(uint32_t), idx_entries, disc->fp) != idx_entries) {
        free(idx);
        rewind(disc->fp);
        return 0;
    }

    disc->is_cso = 1;
    disc->cso_block_size = block_size;
    disc->cso_align = align;
    disc->cso_index = idx;
    disc->cso_index_count = idx_entries;
    disc->raw_sector_size = CDVD_SECTOR_SIZE;
    disc->data_offset = 0u;
    disc->sector_count = (uint32_t)(total_bytes / CDVD_SECTOR_SIZE);
    rewind(disc->fp);
    return 1;
}

static int cdvd_detect_geometry(cdvd_disc_t *disc) {
    if (!disc || !disc->fp || disc->file_size == 0u) {
        return -1;
    }
    if (cdvd_try_init_cso(disc)) {
        return 0;
    }

    uint8_t probe[6];
    if (disc->file_size >= 17ull * CDVD_SECTOR_SIZE) {
        if (fseek(disc->fp, (long)(16ull * CDVD_SECTOR_SIZE + 1ull), SEEK_SET) == 0 &&
            fread(probe, 1u, 5u, disc->fp) == 5u &&
            memcmp(probe, "CD001", 5) == 0) {
            disc->raw_sector_size = CDVD_SECTOR_SIZE;
            disc->data_offset = 0u;
            disc->sector_count = (uint32_t)(disc->file_size / CDVD_SECTOR_SIZE);
            rewind(disc->fp);
            return 0;
        }
    }
    if (disc->file_size >= 17ull * CDVD_RAW_SECTOR_SIZE) {
        if (fseek(disc->fp, (long)(16ull * CDVD_RAW_SECTOR_SIZE + CDVD_RAW_DATA_OFFSET + 1ull), SEEK_SET) == 0 &&
            fread(probe, 1u, 5u, disc->fp) == 5u &&
            memcmp(probe, "CD001", 5) == 0) {
            disc->raw_sector_size = CDVD_RAW_SECTOR_SIZE;
            disc->data_offset = CDVD_RAW_DATA_OFFSET;
            disc->sector_count = (uint32_t)(disc->file_size / CDVD_RAW_SECTOR_SIZE);
            rewind(disc->fp);
            return 0;
        }
    }
    if ((disc->file_size % CDVD_RAW_SECTOR_SIZE) == 0u &&
        (disc->file_size % CDVD_SECTOR_SIZE) != 0u) {
        disc->raw_sector_size = CDVD_RAW_SECTOR_SIZE;
        disc->data_offset = CDVD_RAW_DATA_OFFSET;
        disc->sector_count = (uint32_t)(disc->file_size / CDVD_RAW_SECTOR_SIZE);
    } else {
        disc->raw_sector_size = CDVD_SECTOR_SIZE;
        disc->data_offset = 0u;
        disc->sector_count = (uint32_t)(disc->file_size / CDVD_SECTOR_SIZE);
    }
    rewind(disc->fp);
    return 0;
}

static int cdvd_init_from_fp(cdvd_disc_t *disc, FILE *fp) {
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
    return cdvd_detect_geometry(disc);
}

int cdvd_open(cdvd_disc_t *disc, const char *iso_path) {
    if (!disc || !iso_path || iso_path[0] == '\0') {
        return -1;
    }
    memset(disc, 0, sizeof(*disc));
    FILE *fp = fopen(iso_path, "rb");
    if (!fp) {
        return -1;
    }
    return cdvd_init_from_fp(disc, fp);
}

int cdvd_open_fd(cdvd_disc_t *disc, int fd) {
    if (!disc || fd < 0) {
        return -1;
    }
    memset(disc, 0, sizeof(*disc));
    int dup_fd = dup(fd);
    if (dup_fd < 0) {
        return -1;
    }
    FILE *fp = fdopen(dup_fd, "rb");
    if (!fp) {
        close(dup_fd);
        return -1;
    }
    return cdvd_init_from_fp(disc, fp);
}

void cdvd_close(cdvd_disc_t *disc) {
    if (!disc) {
        return;
    }
    if (disc->fp) {
        fclose(disc->fp);
        disc->fp = NULL;
    }
    free(disc->cso_index);
    disc->cso_index = NULL;
    disc->cso_index_count = 0u;
    disc->is_cso = 0;
    disc->cso_block_size = 0u;
    disc->cso_align = 0u;
    disc->file_size = 0u;
    disc->sector_count = 0u;
    disc->raw_sector_size = 0u;
    disc->data_offset = 0u;
}

static int cdvd_read_cso_block(cdvd_disc_t *disc, uint32_t block_idx, uint8_t *out_block) {
    if (!disc->cso_index || (size_t)(block_idx + 1u) >= disc->cso_index_count) {
        return -1;
    }
    uint32_t raw_cur = disc->cso_index[block_idx];
    uint32_t raw_next = disc->cso_index[block_idx + 1u];
    int plain = (raw_cur & 0x80000000u) != 0;
    uint64_t pos = (uint64_t)(raw_cur & 0x7FFFFFFFu) << disc->cso_align;
    uint64_t next_pos = (uint64_t)(raw_next & 0x7FFFFFFFu) << disc->cso_align;
    if (next_pos <= pos || next_pos > disc->file_size) {
        return -1;
    }
    size_t comp_len = (size_t)(next_pos - pos);
    if (fseek(disc->fp, (long)pos, SEEK_SET) != 0) {
        return -1;
    }
    if (plain) {
        size_t to_read = (comp_len < disc->cso_block_size) ? comp_len : disc->cso_block_size;
        memset(out_block, 0, disc->cso_block_size);
        return (fread(out_block, 1u, to_read, disc->fp) == to_read) ? 0 : -1;
    }

    uint8_t *comp_buf = (uint8_t *)malloc(comp_len);
    if (!comp_buf) {
        return -1;
    }
    if (fread(comp_buf, 1u, comp_len, disc->fp) != comp_len) {
        free(comp_buf);
        return -1;
    }

    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    /* CISO memakai raw deflate (-MAX_WBITS) */
    if (inflateInit2(&strm, -MAX_WBITS) != Z_OK) {
        free(comp_buf);
        return -1;
    }
    strm.next_in = comp_buf;
    strm.avail_in = (uInt)comp_len;
    strm.next_out = out_block;
    strm.avail_out = (uInt)disc->cso_block_size;
    int ret = inflate(&strm, Z_FINISH);
    inflateEnd(&strm);
    free(comp_buf);
    return (ret == Z_STREAM_END) ? 0 : -1;
}

int cdvd_read_sectors(cdvd_disc_t *disc, uint32_t lsn, uint32_t count, void *dst) {
    if (!disc || !disc->fp || !dst || count == 0u || disc->raw_sector_size == 0u) {
        return -1;
    }
    uint8_t *out = (uint8_t *)dst;

    if (disc->is_cso) {
        uint8_t *blk_buf = (uint8_t *)malloc(disc->cso_block_size);
        if (!blk_buf) {
            return -1;
        }
        uint32_t sectors_per_block = disc->cso_block_size / CDVD_SECTOR_SIZE;
        uint32_t cached_block = 0xFFFFFFFFu;

        for (uint32_t i = 0u; i < count; i++) {
            uint32_t cur_lsn = lsn + i;
            if (cur_lsn >= disc->sector_count) {
                free(blk_buf);
                return -1;
            }
            uint32_t b_idx = cur_lsn / sectors_per_block;
            uint32_t b_off = (cur_lsn % sectors_per_block) * CDVD_SECTOR_SIZE;
            if (b_idx != cached_block) {
                if (cdvd_read_cso_block(disc, b_idx, blk_buf) != 0) {
                    free(blk_buf);
                    return -1;
                }
                cached_block = b_idx;
            }
            memcpy(out + (size_t)i * CDVD_SECTOR_SIZE, blk_buf + b_off, CDVD_SECTOR_SIZE);
        }
        free(blk_buf);
        return 0;
    }

    for (uint32_t i = 0u; i < count; i++) {
        uint64_t offset = (uint64_t)(lsn + i) * disc->raw_sector_size + disc->data_offset;
        if (offset + CDVD_SECTOR_SIZE > disc->file_size) {
            return -1;
        }
        if (fseek(disc->fp, (long)offset, SEEK_SET) != 0) {
            return -1;
        }
        if (fread(out + (size_t)i * CDVD_SECTOR_SIZE, 1u, CDVD_SECTOR_SIZE, disc->fp) != CDVD_SECTOR_SIZE) {
            return -1;
        }
    }
    return 0;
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

int cdvd_read_file_at_offset(cdvd_disc_t *disc, const char *name, uint32_t file_offset, uint8_t *dst, size_t len) {
    if (!disc || !disc->fp || !name || !dst || len == 0u) {
        return -1;
    }
    uint32_t lsn = 0u;
    uint32_t sz = 0u;
    if (cdvd_find_root_entry(disc, name, &lsn, &sz) != 0) {
        return -1;
    }
    if ((uint64_t)file_offset + (uint64_t)len > (uint64_t)sz) {
        return -1;
    }
    uint32_t start_sec = lsn + (file_offset / CDVD_SECTOR_SIZE);
    uint32_t sec_off = file_offset % CDVD_SECTOR_SIZE;
    uint32_t sec_span = (sec_off + (uint32_t)len + CDVD_SECTOR_SIZE - 1u) / CDVD_SECTOR_SIZE;

    uint8_t *tmp = (uint8_t *)malloc((size_t)sec_span * CDVD_SECTOR_SIZE);
    if (!tmp) {
        return -1;
    }
    if (cdvd_read_sectors(disc, start_sec, sec_span, tmp) != 0) {
        free(tmp);
        return -1;
    }
    memcpy(dst, tmp + sec_off, len);
    free(tmp);
    return 0;
}
