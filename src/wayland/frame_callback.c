#include <stdint.h>
#include <wayland-client.h>

#include "../trumpet.h"
#include "../display/trumpet_render.h"
#include "frame_callback.h"

static void on_frame_done(void *data, struct wl_callback *cb, uint32_t time);

struct wl_callback_listener frame_callback_listener = {
    &on_frame_done
};

static void on_frame_done(void *data, struct wl_callback *cb, uint32_t time) {
    struct trumpet_state *s = data;

    if (s->cb != cb)
        wl_callback_destroy(s->cb);
    wl_callback_destroy(cb);
    s->cb = NULL;

    if (!s->running) 
        return;

    trumpet_render(s, SURFACE_W * SURFACE_H);

    wl_surface_attach(s->surface, s->buffer, 0, 0);
    wl_surface_damage_buffer(s->surface, 0, 0, SURFACE_W, SURFACE_H);

    s->cb = wl_surface_frame(s->surface);
    if (!s->cb)
        return;

    wl_callback_add_listener(s->cb, &frame_callback_listener, s);

    wl_surface_commit(s->surface);
}
