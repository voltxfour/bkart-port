#ifndef EE_MEMORY_H
#define EE_MEMORY_H

#include <stddef.h>
#include <stdint.h>

#define PS2_RAM_SIZE (32u * 1024u * 1024u)
#define PS2_SCRATCHPAD_SIZE (16u * 1024u)
#define PS2_SCRATCHPAD_BASE 0x70000000u

typedef struct {
    uint8_t *ram;
    size_t size;
    uint8_t scratchpad[PS2_SCRATCHPAD_SIZE];
} ee_mem_t;

int ee_mem_init(ee_mem_t *mem, size_t size);
void ee_mem_free(ee_mem_t *mem);

uint32_t ee_buf_read32(const uint8_t *ram, uint32_t addr);
void ee_buf_write32(uint8_t *ram, uint32_t addr, uint32_t val);
uint64_t ee_buf_read64(const uint8_t *ram, uint32_t addr);
void ee_buf_write64(uint8_t *ram, uint32_t addr, uint64_t val);

uint32_t ee_mem_read32(const ee_mem_t *mem, uint32_t addr);
void ee_mem_write32(ee_mem_t *mem, uint32_t addr, uint32_t val);
uint64_t ee_mem_read64(const ee_mem_t *mem, uint32_t addr);
void ee_mem_write64(ee_mem_t *mem, uint32_t addr, uint64_t val);

#endif
