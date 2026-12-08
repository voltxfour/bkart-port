#include <stdlib.h>
#include <string.h>
#include "elf_loader.h"

#define PT_LOAD 1u

static uint16_t rd_u16_le(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

int elf_load_from_disc(cdvd_disc_t *disc, const char *elf_name, ee_mem_t *mem, elf_load_info_t *out_info) {
    if (!disc || !disc->fp || !elf_name || elf_name[0] == '\0' || !mem || !mem->ram || !out_info) {
        return -1;
    }
    memset(out_info, 0, sizeof(*out_info));

    uint32_t lsn = 0u;
    uint32_t file_sz = 0u;
    if (cdvd_find_root_entry(disc, elf_name, &lsn, &file_sz) != 0) {
        return -1;
    }
    if (file_sz < 52u) {
        return -1;
    }

    uint32_t sectors_needed = (file_sz + CDVD_SECTOR_SIZE - 1u) / CDVD_SECTOR_SIZE;
    uint8_t *buf = (uint8_t *)malloc((size_t)sectors_needed * CDVD_SECTOR_SIZE);
    if (!buf) {
        return -1;
    }
    if (cdvd_read_sectors(disc, lsn, sectors_needed, buf) != 0) {
        free(buf);
        return -1;
    }

    /* Validasi magic ELF: 0x7F 'E' 'L' 'F' */
    if (buf[0] != 0x7Fu || buf[1] != 'E' || buf[2] != 'L' || buf[3] != 'F') {
        free(buf);
        return -1;
    }

    uint32_t e_entry = rd_u32_le(buf + 24);
    uint32_t e_phoff = rd_u32_le(buf + 28);
    uint16_t e_phentsize = rd_u16_le(buf + 42);
    uint16_t e_phnum = rd_u16_le(buf + 44);

    out_info->entry_addr = e_entry;
    out_info->program_headers = (uint32_t)e_phnum;

    if (e_phoff == 0u || e_phentsize < 32u || e_phnum == 0u) {
        free(buf);
        return -1;
    }
    if ((uint64_t)e_phoff + (uint64_t)e_phentsize * (uint64_t)e_phnum > (uint64_t)file_sz) {
        free(buf);
        return -1;
    }

    for (uint16_t i = 0u; i < e_phnum; i++) {
        const uint8_t *ph = buf + e_phoff + (size_t)i * (size_t)e_phentsize;
        uint32_t p_type = rd_u32_le(ph + 0);
        uint32_t p_offset = rd_u32_le(ph + 4);
        uint32_t p_vaddr = rd_u32_le(ph + 8);
        uint32_t p_filesz = rd_u32_le(ph + 16);
        uint32_t p_memsz = rd_u32_le(ph + 20);

        if (p_type != PT_LOAD) {
            continue;
        }
        if ((uint64_t)p_offset + (uint64_t)p_filesz > (uint64_t)file_sz) {
            free(buf);
            return -1;
        }
        if (p_memsz > 0u) {
            uint32_t phys = p_vaddr & 0x01FFFFFFu;
            if ((uint64_t)phys + (uint64_t)p_memsz <= (uint64_t)mem->size) {
                memset(mem->ram + phys, 0, (size_t)p_memsz);
                if (p_filesz > 0u) {
                    memcpy(mem->ram + phys, buf + p_offset, (size_t)p_filesz);
                }
                out_info->loaded_segments += 1u;
                out_info->total_loaded_bytes += p_memsz;
            }
        }
    }

    free(buf);
    return (out_info->loaded_segments > 0u) ? 0 : -1;
}
