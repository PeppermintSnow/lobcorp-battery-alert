#include <bits/time.h>
#include <limits.h>
#include <poll.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <systemd/sd-bus.h>
#include <unistd.h>

#include <wayland-client.h>

#include "trumpet.h"
#include "watcher/battery_watch.h"

int main() {
    struct trumpet_state s = {0};

    trumpet_init(&s);
    bat_init(&s);

    if (s.level > 0)
        trumpet_start(&s);

    while (1) {
        wl_display_flush(s.display);

        struct pollfd fds[2] = {
            { .fd = sd_bus_get_fd(s.bus),
              .events = POLLIN,
              .revents = 0 },
            { .fd = wl_display_get_fd(s.display),
              .events = POLLIN,
              .revents = 0 },
        };

        int timeout_ms = 0;
        uint64_t timeout_usec = UINT64_MAX;
        sd_bus_get_timeout(s.bus, &timeout_usec);
        if (timeout_usec == UINT64_MAX) {
            timeout_ms = -1;
        } else {
            struct timespec ts;
            clock_gettime(CLOCK_MONOTONIC, &ts);
            uint64_t now_usec = (ts.tv_sec * 1000000) + (ts.tv_nsec / 1000);
            
            if (timeout_usec <= now_usec) {
                timeout_ms = 0;
            } else {
                uint64_t diff_ms = (timeout_usec - now_usec + 999) / 1000;
                timeout_ms = diff_ms > INT_MAX ? INT_MAX : diff_ms;
            }
        }

        poll(fds, 2, timeout_ms);

        if (fds[0].revents) {
            while (sd_bus_process(s.bus, NULL) > 0) {}
            if (s.level == 0 && s.running) {
                trumpet_stop(&s);
            } else if (s.level > 0 && s.level != s.last_level) {
                if (s.running)
                    trumpet_stop(&s);
                trumpet_start(&s);
            }
        }

        if (fds[1].revents) {
            if (wl_display_dispatch(s.display) < 0)
                break;
        }
    }

    bat_destroy(&s);
    trumpet_stop(&s);
    trumpet_destroy(&s);
    
    return EXIT_SUCCESS;
}
