#ifndef CDVD_IO_H
#define CDVD_IO_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CDVD_SECTOR_SIZE 2048u

typedef struct {
    FILE *fp;
    uint64_t file_size;
    uint32_t sector_count;
} cdvd_disc_t;

int cdvd_open(cdvd_disc_t *disc, const char *iso_path);
void cdvd_close(cdvd_disc_t *disc);
int cdvd_read_sectors(cdvd_disc_t *disc, uint32_t lsn, uint32_t count, void *dst);

#endif

int cdvd_find_root_entry(cdvd_disc_t *disc, const char *name, uint32_t *out_lsn, uint32_t *out_size);

int cdvd_read_file(cdvd_disc_t *disc, const char *name, uint8_t *dst, size_t dst_cap, uint32_t *out_size);

int cdvd_read_file(cdvd_disc_t *disc, const char *name, uint8_t *dst, size_t dst_cap, uint32_t *out_size);
