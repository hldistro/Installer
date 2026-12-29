#define _POSIX_C_SOURCE 200809L
#include "../src/backend.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int main(void)
{
    if (geteuid() == 0) { fprintf(stderr, "Run this test without root privileges.\n"); return 1; }
    InstallBackend backend = {0};
    assert(backend_start(&backend, "/dev/does-not-exist", "testuser", "secret"));
    int progress = 0, state = 0;
    char message[256] = "";
    struct timespec delay = {0, 10000000};
    for (int i = 0; i < 500 && !state; ++i) {
        state = backend_poll(&backend, &progress, message, sizeof message);
        if (!state) nanosleep(&delay, NULL);
    }
    assert(state == -1);
    assert(progress == 0);
    assert(strstr(message, "root"));
    puts("Backend refuses non-root installation and reports the failure.");
    return 0;
}
