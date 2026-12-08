#ifndef ELF_LOADER_H
#define ELF_LOADER_H

#include <stddef.h>
#include <stdint.h>
#include "cdvd_io.h"
#include "ee_memory.h"

typedef struct {
    uint32_t entry_addr;
    uint32_t program_headers;
    uint32_t loaded_segments;
    uint32_t total_loaded_bytes;
} elf_load_info_t;

int elf_load_from_disc(cdvd_disc_t *disc, const char *elf_name, ee_mem_t *mem, elf_load_info_t *out_info);

#endif
