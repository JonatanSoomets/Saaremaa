#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <wayland-server-core.h>

#include "server.h"
#include "window.h"
#include "ipc.h"

#define IPC_SOCKET_PATH "/tmp/saaremaa.sock"

static int ipc_accept(int fd, uint32_t mask, void *data) {
    (void)mask;
    struct saaremaa_server *server = data;
    int client_fd = accept(fd, NULL, NULL);
    if (client_fd < 0) return 0;

    char buf[4096];
    ssize_t n = recv(client_fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) {
        close(client_fd);
        return 0;
    }
    buf[n] = '\0';

    char response[4096] = "{}";

    if (strcmp(buf, "list-windows") == 0) {
        strcpy(response, "[");
        int count = 0;
        struct saaremaa_window *window;
        wl_list_for_each(window, &server->windows, link) {
            if (count > 0) strcat(response, ",");
            char entry[512];
            snprintf(entry, sizeof(entry),
                "{\"id\":%p,\"title\":\"%s\",\"workspace\":%d,\"mapped\":%s}",
                (void*)window,
                window->xdg_toplevel->title ? window->xdg_toplevel->title : "",
                window->workspace + 1,
                window->mapped ? "true" : "false");
            strcat(response, entry);
            count++;
        }
        strcat(response, "]");
    } else if (strncmp(buf, "focus ", 6) == 0) {
        void *ptr = NULL;
        sscanf(buf + 6, "%p", &ptr);
        struct saaremaa_window *window;
        wl_list_for_each(window, &server->windows, link) {
            if ((void*)window == ptr) {
                window_focus(window);
                break;
            }
        }
        strcpy(response, "{\"ok\":true}");
    } else if (strncmp(buf, "workspace ", 10) == 0) {
        int ws = atoi(buf + 10) - 1;
        if (ws >= 0 && ws < 9) workspace_switch(server, ws);
        strcpy(response, "{\"ok\":true}");
    } else if (strcmp(buf, "get-workspace") == 0) {
        snprintf(response, sizeof(response), "{\"workspace\":%d}", server->active_workspace + 1);
    }

    send(client_fd, response, strlen(response), 0);
    close(client_fd);
    return 0;
}

bool ipc_init(struct saaremaa_server *server) {
    unlink(IPC_SOCKET_PATH);
    server->ipc_socket = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server->ipc_socket < 0) return false;

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, IPC_SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(server->ipc_socket, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(server->ipc_socket);
        return false;
    }

    if (listen(server->ipc_socket, 5) < 0) {
        close(server->ipc_socket);
        return false;
    }

    server->ipc_source = wl_event_loop_add_fd(server->wl_event_loop, server->ipc_socket, WL_EVENT_READABLE, ipc_accept, server);
    return server->ipc_source != NULL;
}

void ipc_finish(struct saaremaa_server *server) {
    if (server->ipc_source) {
        wl_event_source_remove(server->ipc_source);
    }
    close(server->ipc_socket);
    unlink(IPC_SOCKET_PATH);
}

void ipc_broadcast(struct saaremaa_server *server, const char *message) {
    (void)server;
    (void)message;
}
