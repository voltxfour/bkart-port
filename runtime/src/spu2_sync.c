#include <string.h>
#include "spu2_sync.h"

void spu2_sync_reset(spu2_sync_state_t *s, uint32_t target_fps, uint32_t sample_rate) {
    if (!s) {
        return;
    }
    memset(s, 0, sizeof(*s));
    s->target_fps = (target_fps > 0u) ? target_fps : 60u;
    s->sample_rate = (sample_rate > 0u) ? sample_rate : 48000u;
    s->max_steps_override = 4096u;
}

void spu2_sync_apply_game_profile(spu2_sync_state_t *s, const char *elf_name) {
    if (!s) {
        return;
    }
    if (elf_name && (strstr(elf_name, "SLES_513.02") != NULL || strstr(elf_name, "SLUS_210.51") != NULL)) {
        s->max_steps_override = 4096u;
    }
}

void spu2_sync_step_frame(spu2_sync_state_t *s) {
    if (!s) {
        return;
    }
    s->frame_ticks += 1u;
    uint32_t spf = (s->target_fps > 0u) ? (s->sample_rate / s->target_fps) : 800u;
    s->audio_samples_queued += (uint64_t)spf;
}
