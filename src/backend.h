#ifndef INSTALLER_BACKEND_H
#define INSTALLER_BACKEND_H
#include <stdbool.h>
#include <sys/types.h>
typedef struct { char path[128]; char detail[160]; } InstallDisk;
typedef struct { pid_t pid; int fd; char buffer[2048]; int used; } InstallBackend;
int backend_disks(InstallDisk disks[2]);
bool backend_start(InstallBackend *backend, const char *disk, const char *username, const char *password);
int backend_poll(InstallBackend *backend, int *progress, char *message, int capacity);
#endif
