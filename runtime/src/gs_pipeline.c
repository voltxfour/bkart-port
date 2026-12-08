#include <string.h>
#include "gs_pipeline.h"

void gs_pipeline_reset(gs_pipeline_state_t *p) {
    if (!p) {
        return;
    }
    memset(p, 0, sizeof(*p));
}

int gs_pipeline_submit(gs_pipeline_state_t *p, gs_fb_t *fb, const gs_cmd_t *cmd) {
    if (!p || !cmd) {
        return -1;
    }
    p->packets_processed += 1u;
    p->last_cmd_type = cmd->type;

    if (cmd->type == GS_CMD_CLEAR) {
        if (fb && fb->pixels) {
            gs_fb_clear(fb, cmd->color_rgba);
        }
        p->draw_calls += 1u;
        p->primitives_drawn += 1u;
        return 0;
    }

    if (cmd->type == GS_CMD_SPRITE || cmd->type == GS_CMD_VIF_UPLOAD) {
        if (fb && fb->pixels) {
            gs_fb_fill_rect(fb, cmd->x, cmd->y, cmd->w, cmd->h, cmd->color_rgba);
        }
        p->draw_calls += 1u;
        p->primitives_drawn += 1u;
        return 0;
    }

    return 0;
}
