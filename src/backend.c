#define _POSIX_C_SOURCE 200809L
#include "backend.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <errno.h>
#include <stdlib.h>
#include <signal.h>

int backend_disks(InstallDisk disks[2])
{
    FILE *f = popen("bash assets/backend/install.sh --list", "r");
    if (!f) return 0;
    int count = 0;
    char line[512];
    while (fgets(line, sizeof line, f) && count < 2) {
        char path[128], size[32], model[128] = "";
        if (sscanf(line, "%127s %31s %127[^\n]", path, size, model) < 2) continue;
        snprintf(disks[count].path, sizeof disks[count].path, "%s", path);
        snprintf(disks[count].detail, sizeof disks[count].detail, "%.30s  %.120s", size, model);
        ++count;
    }
    pclose(f);
    return count;
}

bool backend_start(InstallBackend *b, const char *disk, const char *username, const char *password)
{
    signal(SIGPIPE, SIG_IGN);
    int input[2], output[2];
    if (pipe(input)) return false;
    if (pipe(output)) { close(input[0]); close(input[1]); return false; }
    pid_t pid = fork();
    if (pid < 0) { close(input[0]); close(input[1]); close(output[0]); close(output[1]); return false; }
    if (!pid) {
        dup2(input[0], STDIN_FILENO); dup2(output[1], STDOUT_FILENO); dup2(output[1], STDERR_FILENO);
        close(input[0]); close(input[1]); close(output[0]); close(output[1]);
        execl("/bin/bash", "bash", "assets/backend/install.sh", disk, username, (char *)NULL);
        _exit(127);
    }
    close(input[0]); close(output[1]);
    size_t len = strlen(password), offset = 0;
    while (offset < len) { ssize_t n = write(input[1], password + offset, len - offset); if (n <= 0) break; offset += (size_t)n; }
    (void)write(input[1], "\n", 1); close(input[1]);
    fcntl(output[0], F_SETFL, fcntl(output[0], F_GETFL) | O_NONBLOCK);
    *b = (InstallBackend){.pid = pid, .fd = output[0]};
    return true;
}

int backend_poll(InstallBackend *b, int *progress, char *message, int capacity)
{
    char chunk[1024]; ssize_t n;
    while ((n = read(b->fd, chunk, sizeof chunk)) > 0) {
        for (ssize_t i = 0; i < n; ++i) {
            if (chunk[i] == '\n' || chunk[i] == '\r') {
                b->buffer[b->used] = 0;
                if (!strncmp(b->buffer, "PROGRESS ", 9)) {
                    int value = atoi(b->buffer + 9);
                    if (value >= 0 && value <= 100) *progress = value;
                } else if (b->used) snprintf(message, (size_t)capacity, "%s", b->buffer);
                b->used = 0;
            } else if (b->used < (int)sizeof(b->buffer) - 1) b->buffer[b->used++] = chunk[i];
        }
    }
    int status;
    pid_t result = waitpid(b->pid, &status, WNOHANG);
    if (!result) return 0;
    close(b->fd); b->fd = -1; b->pid = 0;
    return result > 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0 ? 1 : -1;
}
