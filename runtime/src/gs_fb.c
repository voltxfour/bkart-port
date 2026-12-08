#include <stdlib.h>
#include <string.h>
#include "gs_fb.h"

int gs_fb_init(gs_fb_t *fb, uint32_t width, uint32_t height) {
    if (!fb || width == 0u || height == 0u) {
        return -1;
    }
    memset(fb, 0, sizeof(*fb));
    size_t count = (size_t)width * (size_t)height;
    fb->pixels = (uint32_t *)calloc(count, sizeof(uint32_t));
    if (!fb->pixels) {
        return -1;
    }
    fb->width = width;
    fb->height = height;
    return 0;
}

void gs_fb_free(gs_fb_t *fb) {
    if (!fb) {
        return;
    }
    free(fb->pixels);
    fb->pixels = NULL;
    fb->width = 0u;
    fb->height = 0u;
}

void gs_fb_clear(gs_fb_t *fb, uint32_t rgba) {
    if (!fb || !fb->pixels) {
        return;
    }
    size_t count = (size_t)fb->width * (size_t)fb->height;
    for (size_t i = 0; i < count; i++) {
        fb->pixels[i] = rgba;
    }
    fb->last_clear_rgba = rgba;
    fb->frames_drawn += 1u;
}

void gs_fb_fill_rect(gs_fb_t *fb, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t rgba) {
    if (!fb || !fb->pixels || x >= fb->width || y >= fb->height || w == 0u || h == 0u) {
        return;
    }
    uint32_t x_end = (x + w > fb->width) ? fb->width : (x + w);
    uint32_t y_end = (y + h > fb->height) ? fb->height : (y + h);
    for (uint32_t py = y; py < y_end; py++) {
        uint32_t *row = fb->pixels + (size_t)py * (size_t)fb->width;
        for (uint32_t px = x; px < x_end; px++) {
            row[px] = rgba;
        }
    }
}
