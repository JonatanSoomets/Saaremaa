#ifndef WORKSPACE_H
#define WORKSPACE_H

#include <wayland-server-core.h>

struct saaremaa_server;
struct saaremaa_window;

struct saaremaa_workspace {
    struct wl_list windows;
    int num;
};

void workspace_init(struct saaremaa_workspace *ws, int num);
void workspace_add_window(struct saaremaa_workspace *ws, struct saaremaa_window *window);
void workspace_remove_window(struct saaremaa_workspace *ws, struct saaremaa_window *window);
void workspace_switch(struct saaremaa_server *server, int num);
void workspace_move_window(struct saaremaa_server *server, int num);

#endif
