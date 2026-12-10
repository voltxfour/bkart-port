#ifndef PS2_SLES51302_STUBS_H
#define PS2_SLES51302_STUBS_H

#include <stdint.h>
#include <stddef.h>

#define ADDR_ENTRY_POINT        0x00100008u
#define ADDR_INIT_MAIN_FN       0x0010ab68u
#define ADDR_SEG0_VADDR         0x00100000u
#define ADDR_SEG0_OFF           0x00000080u
#define ADDR_SEG0_FILESZ        0x0177500u
#define ADDR_SEG0_MEMSZ         0x01c2280u
#define ADDR_LOGO_STAGE_VADDR   0x01c50000u
#define LOGO_HEADER_BYTES       64u
#define LOGO_CHUNK_STRIDE       0x4000u

#define ADDR_STR_CDROM0         0x00271dd8u
#define ADDR_STR_ERR_FILE       0x00271d70u
#define ADDR_STR_LOGO_DSI       0x0025d688u

#define ADDR_FN_CD_SEARCH_OPEN  0x00111710u
#define ADDR_FN_CD_SEARCH_SUB   0x00105d50u
#define ADDR_FN_PATH_NORM_CD    0x001117b0u
#define ADDR_FN_GS_DISP_BLOCK   0x0011a9a0u
#define ADDR_FN_VSNPRINTF_LIKE  0x001fdb50u
#define ADDR_FN_LOG_ERR_LIKE    0x001fd790u

#define MMIO_SBUS_SMFLG         0x10001810u
#define MMIO_GS_BASE            0x12000000u

/* Tombol dasar PS2 pad (bitmask) */
#define PS2_PAD_START           0x0008u
#define PS2_PAD_CROSS           0x4000u
#define PS2_PAD_CIRCLE          0x2000u

typedef enum {
    RT_STATE_BOOT = 0,
    RT_STATE_LOGO = 1,
    RT_STATE_MENU = 2,
    RT_STATE_GAMEPLAY = 3
} ps2_rt_state_t;

typedef struct {
    uint8_t *ee_mem;
    size_t   ee_mem_size;
    const char *disc_root_dir;
    int      seg0_loaded;
    int      logo_loaded;
    long     logo_total_bytes;
    uint32_t logo_u32_0;
    uint32_t logo_u32_1;
    uint32_t logo_active_chunk;
    uint32_t logo_active_off;
    uint32_t sbus_smflg;
    uint32_t syscall_count;
    uint32_t disp_width;
    uint32_t disp_height;
    uint32_t gs_writes;
    uint32_t frame_count;
    ps2_rt_state_t state;
    uint32_t pad_buttons;
    uint32_t menu_cursor;
    uint32_t game_ticks;
    int32_t  kart_pos_x;
    uint32_t pc;
    uint32_t gpr[32];
    uint32_t mips_steps;
    uint32_t hook_hits;
    uint32_t branch_count;
    uint32_t last_branch_target;
} ps2_runtime_ctx_t;

int      ps2_rt_init(ps2_runtime_ctx_t *ctx, size_t ram_bytes, const char *disc_root_dir);
void     ps2_rt_shutdown(ps2_runtime_ctx_t *ctx);
int      ps2_rt_resolve_host_path(const ps2_runtime_ctx_t *ctx, const char *ps2_path, char *out_buf, size_t out_sz);
long     ps2_rt_file_size(const ps2_runtime_ctx_t *ctx, const char *ps2_path);
size_t   ps2_rt_read_file_at(const ps2_runtime_ctx_t *ctx, const char *ps2_path, size_t offset, void *dst, size_t len);
int      ps2_rt_load_seg0(ps2_runtime_ctx_t *ctx, const char *elf_ps2_path);
int      ps2_rt_load_logo_header(ps2_runtime_ctx_t *ctx, const char *logo_ps2_path);
int      ps2_rt_present_logo_frame(ps2_runtime_ctx_t *ctx, uint32_t chunk_idx);
void     ps2_rt_set_pad_buttons(ps2_runtime_ctx_t *ctx, uint32_t buttons);
int      ps2_rt_step_menu(ps2_runtime_ctx_t *ctx);
int      ps2_rt_enter_gameplay(ps2_runtime_ctx_t *ctx);
int      ps2_rt_step_gameplay(ps2_runtime_ctx_t *ctx);
int      ps2_rt_step_mips(ps2_runtime_ctx_t *ctx, uint32_t max_steps);
uint32_t ps2_rt_read_u32(const ps2_runtime_ctx_t *ctx, uint32_t vaddr);
uint32_t ps2_rt_mmio_read_u32(const ps2_runtime_ctx_t *ctx, uint32_t addr);
void     ps2_rt_gs_write64(ps2_runtime_ctx_t *ctx, uint32_t reg_offset, uint64_t val);
int32_t  ps2_rt_syscall(ps2_runtime_ctx_t *ctx, uint32_t sys_code);

#endif /* PS2_SLES51302_STUBS_H */
