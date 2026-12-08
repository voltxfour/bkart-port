#ifndef CDVD_IO_H
#define CDVD_IO_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CDVD_SECTOR_SIZE 2048u
#define CDVD_RAW_SECTOR_SIZE 2352u
#define CDVD_RAW_DATA_OFFSET 24u

typedef struct {
    FILE *fp;
    uint64_t file_size;
    uint32_t sector_count;
    uint32_t raw_sector_size;
    uint32_t data_offset;
    int is_cso;
    uint32_t cso_block_size;
    uint8_t cso_align;
    uint32_t *cso_index;
    size_t cso_index_count;
} cdvd_disc_t;

int cdvd_open(cdvd_disc_t *disc, const char *iso_path);
int cdvd_open_fd(cdvd_disc_t *disc, int fd);
void cdvd_close(cdvd_disc_t *disc);
int cdvd_read_sectors(cdvd_disc_t *disc, uint32_t lsn, uint32_t count, void *dst);
int cdvd_find_root_entry(cdvd_disc_t *disc, const char *name, uint32_t *out_lsn, uint32_t *out_size);
int cdvd_read_file(cdvd_disc_t *disc, const char *name, uint8_t *dst, size_t dst_cap, uint32_t *out_size);
int cdvd_read_file_at_offset(cdvd_disc_t *disc, const char *name, uint32_t file_offset, uint8_t *dst, size_t len);

#endif
