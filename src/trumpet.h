#ifndef LCORP_TRUMPETS_TRUMPET_H 
#define LCORP_TRUMPETS_TRUMPET_H

#include <pthread.h>
#include <systemd/sd-bus.h>
#include <wayland-client.h>

#include "wlr-layer-shell-unstable-v1-client.h"

#define SURFACE_W 1920
#define SURFACE_H 1080
#define SURFACE_STRIDE (SURFACE_W * 4)    // 4 channels per pixel: argb

// for linting purposes only; use cflags to inject actual path
#ifndef ASSETS_DIR
#define ASSETS_DIR "" 
#endif

#define TRUMPET_ASSET_PATH(piece, level) ASSETS_DIR "/" #piece #level ".png"
#define TRUMPET_AUDIO_PATH(level) ASSETS_DIR "/trumpet" #level ".wav"

typedef struct trumpet_state {
    // wayland globals
    struct wl_compositor *compositor;
    struct wl_display *display;
    struct wl_registry *registry;
    struct zwlr_layer_shell_v1 *layer_shell;

    // long-lived wayland buffers
    struct wl_buffer *buffer;
    struct wl_shm *shm;
    struct wl_shm_pool *pool;

    // ephemeral wayland buffers
    struct wl_callback *cb;
    struct wl_surface *surface;
    struct zwlr_layer_surface_v1 *layer_surface;

    // trumpet flags
    uint8_t running;        // used for starting/stopping trumpets
    uint8_t configured;     // wayland config flag

    // app buffers
    uint8_t *pool_data;     // mapped pool data
    size_t pool_size;       // size of mapped pool data
    uint32_t *shm_pixels;   // 4-channel WxH buffer; premultiplied ARGB
    uint32_t *master_argb;  // WxH constant buffer of source image; raw ARGB
    pthread_t audio_th;     // audio worker thread

    // alpha oscillation variables
    uint8_t render_first_pass;
    uint16_t alpha;
    int8_t alpha_step;

    // watcher sd_bus primitives
    struct sd_bus *bus;
    struct sd_bus_slot *bus_slot;
                            
    // watcher variables
    uint8_t bat_pct;        // current battery percentage
    uint8_t bat_state;      // 1 = charging; 2 = discharging
    uint8_t level;          // current trumpet level
    uint8_t last_level;     // last trumpet level
} trumpet_state_t;

// binds wayland registries and instantiates shm pool
void trumpet_init(trumpet_state_t *s);

// loads source images to buffers, instantiates surface and layer surface, 
// arms render callback
void trumpet_start(trumpet_state_t *s);

// frees buffers, destroys surface and layer surface, disarms callback, 
// flushes dispatch
void trumpet_stop(trumpet_state_t *s);

// frees app variables from memory
void trumpet_destroy(trumpet_state_t *s);

#endif
