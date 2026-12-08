#ifndef GS_FB_H
#define GS_FB_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t *pixels;
    uint64_t frames_drawn;
    uint32_t last_clear_rgba;
} gs_fb_t;

int gs_fb_init(gs_fb_t *fb, uint32_t width, uint32_t height);
void gs_fb_free(gs_fb_t *fb);
void gs_fb_clear(gs_fb_t *fb, uint32_t rgba);
void gs_fb_fill_rect(gs_fb_t *fb, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t rgba);

#endif
