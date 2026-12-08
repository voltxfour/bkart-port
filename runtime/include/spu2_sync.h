#ifndef SPU2_SYNC_H
#define SPU2_SYNC_H

#include <stdint.h>

typedef struct {
    uint64_t frame_ticks;
    uint64_t audio_samples_queued;
    uint32_t sample_rate;
    uint32_t target_fps;
    uint32_t max_steps_override;
} spu2_sync_state_t;

void spu2_sync_reset(spu2_sync_state_t *s, uint32_t target_fps, uint32_t sample_rate);
void spu2_sync_apply_game_profile(spu2_sync_state_t *s, const char *elf_name);
void spu2_sync_step_frame(spu2_sync_state_t *s);

#endif
