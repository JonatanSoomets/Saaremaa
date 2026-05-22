#ifndef IPC_H
#define IPC_H

#include <stdbool.h>

struct saaremaa_server;

bool ipc_init(struct saaremaa_server *server);
void ipc_finish(struct saaremaa_server *server);
void ipc_broadcast(struct saaremaa_server *server, const char *message);

#endif
