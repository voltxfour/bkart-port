#include <stdlib.h>
#include <string.h>
#include "ee_memory.h"

int ee_mem_init(ee_mem_t *mem, size_t size) {
    if (!mem || size == 0) return -1;
    mem->ram = (uint8_t *)calloc(1, size);
    if (!mem->ram) {
        mem->ram_size = 0;
        return -1;
    }
    mem->ram_size = size;
    return 0;
}

void ee_mem_free(ee_mem_t *mem) {
    if (!mem) return;
    free(mem->ram);
    mem->ram = NULL;
    mem->ram_size = 0;
}

static uint32_t mask_vaddr(uint32_t vaddr) {
    return vaddr & 0x1FFFFFFFu;
}

uint32_t ee_read32(const ee_mem_t *mem, uint32_t vaddr) {
    uint32_t off = mask_vaddr(vaddr);
    if (!mem || !mem->ram || (size_t)off + 4u > mem->ram_size) return 0u;
    uint32_t val = 0u;
    memcpy(&val, mem->ram + off, sizeof(val));
    return val;
}

void ee_write32(ee_mem_t *mem, uint32_t vaddr, uint32_t val) {
    uint32_t off = mask_vaddr(vaddr);
    if (!mem || !mem->ram || (size_t)off + 4u > mem->ram_size) return;
    memcpy(mem->ram + off, &val, sizeof(val));
}

uint32_t ee_buf_read32(const uint8_t *ram, uint32_t vaddr) {
    uint32_t off = mask_vaddr(vaddr);
    if (!ram || (size_t)off + 4u > PS2_RAM_SIZE) return 0u;
    uint32_t val = 0u;
    memcpy(&val, ram + off, sizeof(val));
    return val;
}

void ee_buf_write32(uint8_t *ram, uint32_t vaddr, uint32_t val) {
    uint32_t off = mask_vaddr(vaddr);
    if (!ram || (size_t)off + 4u > PS2_RAM_SIZE) return;
    memcpy(ram + off, &val, sizeof(val));
}

uint64_t ee_buf_read64(const uint8_t *ram, uint32_t vaddr) {
    uint32_t off = mask_vaddr(vaddr);
    if (!ram || (size_t)off + 8u > PS2_RAM_SIZE) return 0u;
    uint64_t val = 0u;
    memcpy(&val, ram + off, sizeof(val));
    return val;
}

void ee_buf_write64(uint8_t *ram, uint32_t vaddr, uint64_t val) {
    uint32_t off = mask_vaddr(vaddr);
    if (!ram || (size_t)off + 8u > PS2_RAM_SIZE) return;
    memcpy(ram + off, &val, sizeof(val));
}
