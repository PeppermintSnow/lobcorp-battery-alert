#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client.h>

#include "trumpet.h"

static volatile sig_atomic_t running = 1;

void signal_handle(int sig) {
    running = 0;   
}

int main() {
    signal(SIGINT, signal_handle);
    struct trumpet_state s = {0};

    trumpet_init(&s);
    s.level = 1;
    trumpet_start(&s);

    while (running)
        wl_display_dispatch(s.display);

    trumpet_stop(&s);
    trumpet_destroy(&s);
    

    return EXIT_SUCCESS;
}
