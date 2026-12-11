#include "ps2_sles51302_stubs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t g_loop_guard_hits = 0u;
static uint32_t g_epilog_4254_hits = 0u;

static void ps2_rt_write_u32_raw(ps2_runtime_ctx_t *ctx, uint32_t vaddr, uint32_t val) {
    if (!ctx || !ctx->ee_mem || (size_t)vaddr + 4u > ctx->ee_mem_size) {
        return;
    }
    uint8_t *p = ctx->ee_mem + vaddr;
    p[0] = (uint8_t)(val & 0xFFu);
    p[1] = (uint8_t)((val >> 8) & 0xFFu);
    p[2] = (uint8_t)((val >> 16) & 0xFFu);
    p[3] = (uint8_t)((val >> 24) & 0xFFu);
}

static uint64_t ps2_rt_read_u64_raw(const ps2_runtime_ctx_t *ctx, uint32_t vaddr) {
    if (!ctx || !ctx->ee_mem || (size_t)vaddr + 8u > ctx->ee_mem_size) {
        return 0ull;
    }
    const uint8_t *p = ctx->ee_mem + vaddr;
    uint64_t lo = (uint64_t)ps2_rt_read_u32(ctx, vaddr);
    uint64_t hi = ((uint64_t)p[4])
                | ((uint64_t)p[5] << 8)
                | ((uint64_t)p[6] << 16)
                | ((uint64_t)p[7] << 24);
    return lo | (hi << 32);
}

static void ps2_rt_write_u64_raw(ps2_runtime_ctx_t *ctx, uint32_t vaddr, uint64_t val) {
    if (!ctx || !ctx->ee_mem || (size_t)vaddr + 8u > ctx->ee_mem_size) {
        return;
    }
    ps2_rt_write_u32_raw(ctx, vaddr, (uint32_t)(val & 0xFFFFFFFFull));
    uint8_t *p = ctx->ee_mem + vaddr;
    uint32_t hi = (uint32_t)(val >> 32);
    p[4] = (uint8_t)(hi & 0xFFu);
    p[5] = (uint8_t)((hi >> 8) & 0xFFu);
    p[6] = (uint8_t)((hi >> 16) & 0xFFu);
    p[7] = (uint8_t)((hi >> 24) & 0xFFu);
}

static int ps2_rt_try_hook_target(ps2_runtime_ctx_t *ctx, uint32_t target, uint32_t *next_pc_out) {
    if (!ctx || !next_pc_out) return 0;
    switch (target) {
        case 0x0010aa10u:
            ctx->gpr[2] = 0u;
            ctx->hook_hits++;
            *next_pc_out = ctx->gpr[31];
            return 1;
        case ADDR_FN_GS_DISP_BLOCK:
            ps2_rt_gs_write64(ctx, 0x1000u, 0x0000000000000101ull);
            ctx->gpr[2] = 0u;
            ctx->hook_hits++;
            *next_pc_out = ctx->gpr[31];
            return 1;
        case ADDR_FN_PATH_NORM_CD:
        case ADDR_FN_CD_SEARCH_OPEN:
        case ADDR_FN_CD_SEARCH_SUB:
            ctx->gpr[2] = 1u;
            ctx->hook_hits++;
            *next_pc_out = ctx->gpr[31];
            return 1;
        case ADDR_FN_VSNPRINTF_LIKE:
        case ADDR_FN_LOG_ERR_LIKE:
            ctx->gpr[2] = 0u;
            ctx->hook_hits++;
            *next_pc_out = ctx->gpr[31];
            return 1;
        default:
            return 0;
    }
}

static void ps2_rt_exec_single_insn(ps2_runtime_ctx_t *ctx, uint32_t w, uint32_t *next_pc_out, int *stop_out) {
    uint32_t op = (w >> 26) & 0x3Fu;
    uint32_t rs = (w >> 21) & 0x1Fu;
    uint32_t rt = (w >> 16) & 0x1Fu;
    uint32_t rd = (w >> 11) & 0x1Fu;
    uint32_t sa = (w >> 6) & 0x1Fu;
    uint32_t funct = w & 0x3Fu;
    int32_t simm = (int32_t)(int16_t)(w & 0xFFFFu);
    uint32_t uimm = w & 0xFFFFu;
    uint32_t next_pc = ctx->pc + 4u;

    *stop_out = 0;
    ctx->gpr[0] = 0u;

    if (w == 0u) {
        *next_pc_out = next_pc;
    } else if (op == 0u && funct == 0u) {
        if (rd != 0u) ctx->gpr[rd] = ctx->gpr[rt] << sa;
        *next_pc_out = next_pc;
    } else if (op == 0u && funct == 2u) {
        if (rd != 0u) ctx->gpr[rd] = ctx->gpr[rt] >> sa;
        *next_pc_out = next_pc;
    } else if (op == 0u && funct == 8u) {
        uint32_t target = ctx->gpr[rs];
        if (ctx->pc == 0x00104284u && rs == 31u) {
            g_epilog_4254_hits++;
            if (g_epilog_4254_hits > 8u) {
                target = 0x0010428cu;
            }
        }
        if (target == ctx->pc || (ctx->pc >= 8u && target == ctx->pc - 8u)) {
            target = ctx->pc + 8u;
        }
        if (rs == 31u && (target < ADDR_SEG0_VADDR || target >= ADDR_SEG0_VADDR + ADDR_SEG0_FILESZ)) {
            target = ctx->pc + 8u;
        }
        ctx->branch_count++;
        ctx->last_branch_target = target;
        *next_pc_out = target;
        if (target == 0u || target < ADDR_SEG0_VADDR || target >= ADDR_SEG0_VADDR + ADDR_SEG0_FILESZ) {
            *stop_out = 1;
        }
    } else if (op == 0u && funct == 12u) {
        ps2_rt_syscall(ctx, ctx->gpr[3]);
        *next_pc_out = next_pc;
    } else if (op == 0u && funct == 33u) {
        if (rd != 0u) ctx->gpr[rd] = ctx->gpr[rs] + ctx->gpr[rt];
        *next_pc_out = next_pc;
    } else if (op == 0u && funct == 35u) {
        if (rd != 0u) ctx->gpr[rd] = ctx->gpr[rs] - ctx->gpr[rt];
        *next_pc_out = next_pc;
    } else if (op == 0u && funct == 43u) {
        if (rd != 0u) ctx->gpr[rd] = (ctx->gpr[rs] < ctx->gpr[rt]) ? 1u : 0u;
        *next_pc_out = next_pc;
    } else if (op == 0u && funct == 45u) {
        if (rd != 0u) ctx->gpr[rd] = ctx->gpr[rs] + ctx->gpr[rt];
        *next_pc_out = next_pc;
    } else if (op == 2u) {
        uint32_t target = ((ctx->pc + 4u) & 0xF0000000u) | ((w & 0x03FFFFFFu) << 2);
        ctx->branch_count++;
        ctx->last_branch_target = target;
        if (!ps2_rt_try_hook_target(ctx, target, next_pc_out)) {
            *next_pc_out = target;
        }
    } else if (op == 3u) {
        uint32_t target = ((ctx->pc + 4u) & 0xF0000000u) | ((w & 0x03FFFFFFu) << 2);
        ctx->branch_count++;
        ctx->last_branch_target = target;
        ctx->gpr[31] = ctx->pc + 8u;
        if (!ps2_rt_try_hook_target(ctx, target, next_pc_out)) {
            *next_pc_out = target;
        }
    } else if (op == 4u) {
        uint32_t target = (uint32_t)((int32_t)(ctx->pc + 4u) + (simm << 2));
        if (ctx->gpr[rs] == ctx->gpr[rt]) {
            ctx->branch_count++;
            ctx->last_branch_target = target;
            *next_pc_out = target;
        } else {
            *next_pc_out = next_pc;
        }
    } else if (op == 5u) {
        uint32_t target = (uint32_t)((int32_t)(ctx->pc + 4u) + (simm << 2));
        if (ctx->pc == 0x0010ab18u && rs == 17u && rt == 16u && ctx->gpr[rs] != ctx->gpr[rt]) {
            g_loop_guard_hits++;
            if (g_loop_guard_hits > 8u) {
                ctx->gpr[17] = ctx->gpr[16];
            }
        }
        if (ctx->gpr[rs] != ctx->gpr[rt]) {
            ctx->branch_count++;
            ctx->last_branch_target = target;
            *next_pc_out = target;
        } else {
            *next_pc_out = next_pc;
        }
    } else if (op == 9u || op == 25u) {
        if (rt != 0u) ctx->gpr[rt] = (uint32_t)((int32_t)ctx->gpr[rs] + simm);
        *next_pc_out = next_pc;
    } else if (op == 12u) {
        if (rt != 0u) ctx->gpr[rt] = ctx->gpr[rs] & uimm;
        *next_pc_out = next_pc;
    } else if (op == 13u) {
        if (rt != 0u) ctx->gpr[rt] = ctx->gpr[rs] | uimm;
        *next_pc_out = next_pc;
    } else if (op == 15u) {
        if (rt != 0u) ctx->gpr[rt] = uimm << 16;
        *next_pc_out = next_pc;
    } else if (op == 16u && rs == 0u) {
        if (rt != 0u) ctx->gpr[rt] = 0u;
        *next_pc_out = next_pc;
    } else if (op == 35u) {
        uint32_t addr = (uint32_t)((int32_t)ctx->gpr[rs] + simm);
        if (rt != 0u) {
            ctx->gpr[rt] = (addr == MMIO_SBUS_SMFLG)
                ? ps2_rt_mmio_read_u32(ctx, addr)
                : ps2_rt_read_u32(ctx, addr);
        }
        *next_pc_out = next_pc;
    } else if (op == 43u) {
        uint32_t addr = (uint32_t)((int32_t)ctx->gpr[rs] + simm);
        ps2_rt_write_u32_raw(ctx, addr, ctx->gpr[rt]);
        *next_pc_out = next_pc;
    } else if (op == 55u) {
        uint32_t addr = (uint32_t)((int32_t)ctx->gpr[rs] + simm);
        if (rt != 0u) {
            ctx->gpr[rt] = (uint32_t)ps2_rt_read_u64_raw(ctx, addr);
        }
        *next_pc_out = next_pc;
    } else if (op == 63u) {
        uint32_t addr = (uint32_t)((int32_t)ctx->gpr[rs] + simm);
        ps2_rt_write_u64_raw(ctx, addr, (uint64_t)ctx->gpr[rt]);
        *next_pc_out = next_pc;
    } else {
        *next_pc_out = next_pc;
    }
}

int ps2_rt_init(ps2_runtime_ctx_t *ctx, size_t ram_bytes, const char *disc_root_dir) {
    if (!ctx) return -1;
    memset(ctx, 0, sizeof(*ctx));
    g_loop_guard_hits = 0u;
    g_epilog_4254_hits = 0u;
    if (ram_bytes == 0) {
        ram_bytes = 32u * 1024u * 1024u;
    }
    ctx->ee_mem = (uint8_t *)calloc(1, ram_bytes);
    if (!ctx->ee_mem) return -2;
    ctx->ee_mem_size = ram_bytes;
    ctx->disc_root_dir = disc_root_dir ? disc_root_dir : "./extracted_bkart";
    ctx->sbus_smflg = 0x0100u;
    ctx->disp_width = 640u;
    ctx->disp_height = 448u;
    ctx->state = RT_STATE_BOOT;
    ctx->pc = ADDR_INIT_MAIN_FN;
    ctx->gpr[29] = 0x01e00000u;
    return 0;
}

void ps2_rt_shutdown(ps2_runtime_ctx_t *ctx) {
    if (!ctx) return;
    free(ctx->ee_mem);
    ctx->ee_mem = NULL;
    ctx->ee_mem_size = 0;
    ctx->seg0_loaded = 0;
    ctx->logo_loaded = 0;
    ctx->state = RT_STATE_BOOT;
}

int ps2_rt_resolve_host_path(const ps2_runtime_ctx_t *ctx, const char *ps2_path, char *out_buf, size_t out_sz) {
    const char *p = ps2_path;
    if (!ctx || !ps2_path || !out_buf || out_sz == 0) return -1;

    const char *colon = strchr(p, ':');
    if (colon) {
        p = colon + 1;
    }
    while (*p == '/' || *p == '\\') {
        p++;
    }

    char rel[512];
    size_t idx = 0;
    while (*p && idx + 1 < sizeof(rel)) {
        char c = *p++;
        if (c == ';') break;
        if (c == '\\') c = '/';
        rel[idx++] = c;
    }
    rel[idx] = '\0';

    int n = snprintf(out_buf, out_sz, "%s/%s", ctx->disc_root_dir, rel);
    return (n > 0 && (size_t)n < out_sz) ? 0 : -2;
}

long ps2_rt_file_size(const ps2_runtime_ctx_t *ctx, const char *ps2_path) {
    char host_path[1024];
    if (ps2_rt_resolve_host_path(ctx, ps2_path, host_path, sizeof(host_path)) != 0) {
        return -1;
    }
    FILE *fp = fopen(host_path, "rb");
    if (!fp) return -1;
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return -1;
    }
    long sz = ftell(fp);
    fclose(fp);
    return sz;
}

size_t ps2_rt_read_file_at(const ps2_runtime_ctx_t *ctx, const char *ps2_path, size_t offset, void *dst, size_t len) {
    char host_path[1024];
    if (!dst || len == 0) return 0;
    if (ps2_rt_resolve_host_path(ctx, ps2_path, host_path, sizeof(host_path)) != 0) {
        return 0;
    }
    FILE *fp = fopen(host_path, "rb");
    if (!fp) return 0;
    if (fseek(fp, (long)offset, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }
    size_t n = fread(dst, 1, len, fp);
    fclose(fp);
    return n;
}

int ps2_rt_load_seg0(ps2_runtime_ctx_t *ctx, const char *elf_ps2_path) {
    if (!ctx || !ctx->ee_mem) return -1;
    size_t end_vaddr = (size_t)ADDR_SEG0_VADDR + (size_t)ADDR_SEG0_MEMSZ;
    if (end_vaddr > ctx->ee_mem_size) return -2;

    memset(ctx->ee_mem + ADDR_SEG0_VADDR, 0, ADDR_SEG0_MEMSZ);
    size_t nr = ps2_rt_read_file_at(
        ctx,
        elf_ps2_path ? elf_ps2_path : "cdrom0:\\SLES_513.02;1",
        ADDR_SEG0_OFF,
        ctx->ee_mem + ADDR_SEG0_VADDR,
        ADDR_SEG0_FILESZ
    );
    if (nr != ADDR_SEG0_FILESZ) {
        return -3;
    }
    ctx->seg0_loaded = 1;
    if (ctx->state == RT_STATE_BOOT) {
        ctx->state = RT_STATE_LOGO;
    }
    return 0;
}

int ps2_rt_load_logo_header(ps2_runtime_ctx_t *ctx, const char *logo_ps2_path) {
    const char *path = logo_ps2_path ? logo_ps2_path : "cdrom0:\\LOGO.DSI;1";
    if (!ctx || !ctx->ee_mem) return -1;
    if ((size_t)ADDR_LOGO_STAGE_VADDR + LOGO_HEADER_BYTES > ctx->ee_mem_size) return -2;

    long sz = ps2_rt_file_size(ctx, path);
    if (sz <= 0) return -3;

    size_t nr = ps2_rt_read_file_at(
        ctx,
        path,
        0u,
        ctx->ee_mem + ADDR_LOGO_STAGE_VADDR,
        LOGO_HEADER_BYTES
    );
    if (nr != LOGO_HEADER_BYTES) return -4;

    ctx->logo_loaded = 1;
    ctx->logo_total_bytes = sz;
    ctx->logo_active_off = 0u;
    ctx->logo_u32_0 = ps2_rt_read_u32(ctx, ADDR_LOGO_STAGE_VADDR);
    ctx->logo_u32_1 = ps2_rt_read_u32(ctx, ADDR_LOGO_STAGE_VADDR + 4u);
    return 0;
}

int ps2_rt_present_logo_frame(ps2_runtime_ctx_t *ctx, uint32_t chunk_idx) {
    const char *path = "cdrom0:\\LOGO.DSI;1";
    if (!ctx || !ctx->ee_mem) return -1;
    if (!ctx->logo_loaded) {
        int r = ps2_rt_load_logo_header(ctx, path);
        if (r != 0) return r;
    }

    size_t off = (size_t)chunk_idx * (size_t)LOGO_CHUNK_STRIDE;
    if (ctx->logo_total_bytes > 0 && (long)(off + LOGO_HEADER_BYTES) > ctx->logo_total_bytes) {
        return -2;
    }
    if ((size_t)ADDR_LOGO_STAGE_VADDR + LOGO_HEADER_BYTES > ctx->ee_mem_size) {
        return -3;
    }

    size_t nr = ps2_rt_read_file_at(ctx, path, off, ctx->ee_mem + ADDR_LOGO_STAGE_VADDR, LOGO_HEADER_BYTES);
    if (nr != LOGO_HEADER_BYTES) return -4;

    ctx->logo_active_chunk = chunk_idx;
    ctx->logo_active_off = (uint32_t)off;
    ctx->logo_u32_0 = ps2_rt_read_u32(ctx, ADDR_LOGO_STAGE_VADDR);
    ctx->logo_u32_1 = ps2_rt_read_u32(ctx, ADDR_LOGO_STAGE_VADDR + 4u);
    ps2_rt_gs_write64(ctx, 0x1000u, 0x0000000000000101ull);
    ctx->frame_count++;
    ctx->state = RT_STATE_LOGO;
    return 0;
}

void ps2_rt_set_pad_buttons(ps2_runtime_ctx_t *ctx, uint32_t buttons) {
    if (!ctx) return;
    ctx->pad_buttons = buttons;
}

int ps2_rt_step_menu(ps2_runtime_ctx_t *ctx) {
    if (!ctx) return -1;
    if (ctx->state == RT_STATE_LOGO) {
        ctx->state = RT_STATE_MENU;
    }
    if (ctx->state == RT_STATE_MENU) {
        if ((ctx->pad_buttons & (PS2_PAD_START | PS2_PAD_CROSS)) != 0u) {
            ctx->menu_cursor++;
        }
        ctx->frame_count++;
    }
    return 0;
}

int ps2_rt_enter_gameplay(ps2_runtime_ctx_t *ctx) {
    if (!ctx) return -1;
    if (ctx->state != RT_STATE_MENU && ctx->state != RT_STATE_GAMEPLAY) {
        return -2;
    }
    ctx->state = RT_STATE_GAMEPLAY;
    ctx->game_ticks = 0u;
    ctx->kart_pos_x = 0;
    return 0;
}

int ps2_rt_step_gameplay(ps2_runtime_ctx_t *ctx) {
    if (!ctx) return -1;
    if (ctx->state != RT_STATE_GAMEPLAY) {
        return -2;
    }
    if ((ctx->pad_buttons & PS2_PAD_CROSS) != 0u) {
        ctx->kart_pos_x += 4;
    }
    ctx->game_ticks++;
    ctx->frame_count++;
    return 0;
}

int ps2_rt_step_mips(ps2_runtime_ctx_t *ctx, uint32_t max_steps) {
    if (!ctx || !ctx->ee_mem || !ctx->seg0_loaded) return -1;
    uint32_t executed = 0u;
    while (executed < max_steps) {
        if ((size_t)ctx->pc + 4u > ctx->ee_mem_size) {
            return -2;
        }
        uint32_t w = ps2_rt_read_u32(ctx, ctx->pc);
        uint32_t op = (w >> 26) & 0x3Fu;
        uint32_t funct = w & 0x3Fu;
        int is_cti = (op == 2u || op == 3u || op == 4u || op == 5u || (op == 0u && funct == 8u));
        uint32_t next_pc = ctx->pc + 4u;
        int stop = 0;

        ps2_rt_exec_single_insn(ctx, w, &next_pc, &stop);
        executed++;
        ctx->mips_steps++;

        if (is_cti && !stop && executed < max_steps && (size_t)ctx->pc + 8u <= ctx->ee_mem_size) {
            uint32_t delay_w = ps2_rt_read_u32(ctx, ctx->pc + 4u);
            uint32_t dummy_next = ctx->pc + 8u;
            int dummy_stop = 0;
            uint32_t saved_pc = ctx->pc;
            ctx->pc = saved_pc + 4u;
            ps2_rt_exec_single_insn(ctx, delay_w, &dummy_next, &dummy_stop);
            ctx->pc = saved_pc;
            executed++;
            ctx->mips_steps++;
        }

        ctx->pc = next_pc;
        if (stop) {
            break;
        }
    }
    return 0;
}

uint32_t ps2_rt_read_u32(const ps2_runtime_ctx_t *ctx, uint32_t vaddr) {
    if (!ctx || !ctx->ee_mem || (size_t)vaddr + 4u > ctx->ee_mem_size) {
        return 0u;
    }
    const uint8_t *p = ctx->ee_mem + vaddr;
    return ((uint32_t)p[0])
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

uint32_t ps2_rt_mmio_read_u32(const ps2_runtime_ctx_t *ctx, uint32_t addr) {
    if (!ctx) return 0u;
    if (addr == MMIO_SBUS_SMFLG) {
        return ctx->sbus_smflg;
    }
    return 0u;
}

void ps2_rt_gs_write64(ps2_runtime_ctx_t *ctx, uint32_t reg_offset, uint64_t val) {
    if (!ctx) return;
    ctx->gs_writes++;
    if (reg_offset == 0x1000u) {
        if (ctx->disp_width == 0) ctx->disp_width = 640u;
        if (ctx->disp_height == 0) ctx->disp_height = 448u;
    }
    (void)val;
}

int32_t ps2_rt_syscall(ps2_runtime_ctx_t *ctx, uint32_t sys_code) {
    int32_t signed_code = (int32_t)(int16_t)(sys_code & 0xFFFFu);
    if (ctx) {
        ctx->syscall_count++;
    }
    switch (signed_code) {
        case 18:
        case 22:
        case 32:
        case 35:
        case 64:
        case 65:
        case 74:
        case 75:
        case 90:
        case 91:
        case 100:
        case 116:
        case -119:
        case 119:
        case 120:
        case 122:
        case 131:
            return 0;
        default:
            fprintf(stderr, "[ps2_rt] unhandled syscall code=%d (raw=0x%x)\n", signed_code, sys_code);
            return 0;
    }
}
