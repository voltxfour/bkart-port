#include <stdlib.h>
#include <string.h>
#include "ee_memory.h"

static uint32_t normalize_ram_addr(uint32_t addr) {
    if (addr >= 0x30000000u && addr < 0x40000000u) {
        return addr - 0x30000000u;
    }
    if (addr >= 0x20000000u && addr < 0x30000000u) {
        return addr - 0x20000000u;
    }
    return addr;
}

int ee_mem_init(ee_mem_t *mem, size_t size) {
    if (!mem || size == 0) {
        return -1;
    }
    memset(mem, 0, sizeof(*mem));
    mem->ram = (uint8_t *)calloc(1, size);
    if (!mem->ram) {
        return -1;
    }
    mem->size = size;
    return 0;
}

void ee_mem_free(ee_mem_t *mem) {
    if (!mem) {
        return;
    }
    free(mem->ram);
    mem->ram = NULL;
    mem->size = 0;
    memset(mem->scratchpad, 0, sizeof(mem->scratchpad));
}

uint32_t ee_buf_read32(const uint8_t *ram, uint32_t addr) {
    uint32_t phys = normalize_ram_addr(addr);
    if (!ram || phys + 4u > PS2_RAM_SIZE) {
        return 0u;
    }
    uint32_t v = 0u;
    memcpy(&v, ram + phys, sizeof(v));
    return v;
}

void ee_buf_write32(uint8_t *ram, uint32_t addr, uint32_t val) {
    uint32_t phys = normalize_ram_addr(addr);
    if (!ram || phys + 4u > PS2_RAM_SIZE) {
        return;
    }
    memcpy(ram + phys, &val, sizeof(val));
}

uint64_t ee_buf_read64(const uint8_t *ram, uint32_t addr) {
    uint32_t phys = normalize_ram_addr(addr);
    if (!ram || phys + 8u > PS2_RAM_SIZE) {
        return 0ull;
    }
    uint64_t v = 0ull;
    memcpy(&v, ram + phys, sizeof(v));
    return v;
}

void ee_buf_write64(uint8_t *ram, uint32_t addr, uint64_t val) {
    uint32_t phys = normalize_ram_addr(addr);
    if (!ram || phys + 8u > PS2_RAM_SIZE) {
        return;
    }
    memcpy(ram + phys, &val, sizeof(val));
}

uint32_t ee_mem_read32(const ee_mem_t *mem, uint32_t addr) {
    if (!mem) {
        return 0u;
    }
    if (addr >= PS2_SCRATCHPAD_BASE && addr + 4u <= PS2_SCRATCHPAD_BASE + PS2_SCRATCHPAD_SIZE) {
        uint32_t v = 0u;
        memcpy(&v, mem->scratchpad + (addr - PS2_SCRATCHPAD_BASE), sizeof(v));
        return v;
    }
    uint32_t phys = normalize_ram_addr(addr);
    if (!mem->ram || phys + 4u > mem->size) {
        return 0u;
    }
    uint32_t v = 0u;
    memcpy(&v, mem->ram + phys, sizeof(v));
    return v;
}

void ee_mem_write32(ee_mem_t *mem, uint32_t addr, uint32_t val) {
    if (!mem) {
        return;
    }
    if (addr >= PS2_SCRATCHPAD_BASE && addr + 4u <= PS2_SCRATCHPAD_BASE + PS2_SCRATCHPAD_SIZE) {
        memcpy(mem->scratchpad + (addr - PS2_SCRATCHPAD_BASE), &val, sizeof(val));
        return;
    }
    uint32_t phys = normalize_ram_addr(addr);
    if (!mem->ram || phys + 4u > mem->size) {
        return;
    }
    memcpy(mem->ram + phys, &val, sizeof(val));
}

uint64_t ee_mem_read64(const ee_mem_t *mem, uint32_t addr) {
    if (!mem) {
        return 0ull;
    }
    if (addr >= PS2_SCRATCHPAD_BASE && addr + 8u <= PS2_SCRATCHPAD_BASE + PS2_SCRATCHPAD_SIZE) {
        uint64_t v = 0ull;
        memcpy(&v, mem->scratchpad + (addr - PS2_SCRATCHPAD_BASE), sizeof(v));
        return v;
    }
    uint32_t phys = normalize_ram_addr(addr);
    if (!mem->ram || phys + 8u > mem->size) {
        return 0ull;
    }
    uint64_t v = 0ull;
    memcpy(&v, mem->ram + phys, sizeof(v));
    return v;
}

void ee_mem_write64(ee_mem_t *mem, uint32_t addr, uint64_t val) {
    if (!mem) {
        return;
    }
    if (addr >= PS2_SCRATCHPAD_BASE && addr + 8u <= PS2_SCRATCHPAD_BASE + PS2_SCRATCHPAD_SIZE) {
        memcpy(mem->scratchpad + (addr - PS2_SCRATCHPAD_BASE), &val, sizeof(val));
        return;
    }
    uint32_t phys = normalize_ram_addr(addr);
    if (!mem->ram || phys + 8u > mem->size) {
        return;
    }
    memcpy(mem->ram + phys, &val, sizeof(val));
}
