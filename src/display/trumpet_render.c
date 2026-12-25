#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include <wayland-client.h>

#include "../trumpet.h"
#include "trumpet_render.h"

static uint32_t compute_alpha(trumpet_state_t *s, int min, int max) {
    s->alpha += s->alpha_step;

    // max; oscillate backward
    if (s->alpha >= max) {
        s->alpha = max;
        s->render_first_pass = 0;
        s->alpha_step = -s->alpha_step;
    }

    // min; oscillate forward
    if (s->alpha <= min) {
        // first pass; fade-in
        if (s->render_first_pass)
            return s->alpha;
        s->alpha = min;
        s->alpha_step = -s->alpha_step;
    }

    return s->alpha;
}

void trumpet_render(trumpet_state_t *s, size_t pixel_count) {
    uint32_t global_a = compute_alpha(s, 128, 255);

    for (size_t i = 0; i < pixel_count; i++) {
        uint32_t pixel = s->master_argb[i];
        uint32_t raw_a = (pixel >> 24) & 0xFF;

        if (raw_a == 0) {
            s->shm_pixels[i] = 0x00000000;
            continue;
        }

        uint8_t r = (pixel >> 16) & 0xFF;
        uint8_t g = (pixel >> 8) & 0xFF;
        uint8_t b = pixel & 0xFF;

        uint32_t pa = (raw_a * global_a + 127) / 255;
        uint32_t pr = (r * pa + 127) / 255;
        uint32_t pg = (g * pa + 127) / 255;
        uint32_t pb = (b * pa + 127) / 255;

        s->shm_pixels[i] = (pa << 24) | (pr << 16) | (pg << 8) | pb;
    }
}
