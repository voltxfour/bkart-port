#ifndef GS_PIPELINE_H
#define GS_PIPELINE_H

#include <stdint.h>
#include "gs_fb.h"

typedef enum {
    GS_CMD_CLEAR = 1,
    GS_CMD_SPRITE = 2,
    GS_CMD_VIF_UPLOAD = 3
} gs_cmd_type_t;

typedef struct {
    uint32_t type;
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
    uint32_t color_rgba;
} gs_cmd_t;

typedef struct {
    uint64_t packets_processed;
    uint64_t draw_calls;
    uint64_t primitives_drawn;
    uint32_t last_cmd_type;
} gs_pipeline_state_t;

void gs_pipeline_reset(gs_pipeline_state_t *p);
int gs_pipeline_submit(gs_pipeline_state_t *p, gs_fb_t *fb, const gs_cmd_t *cmd);

#endif
