#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <wlr/types/wlr_scene.h>

#include "server.h"
#include "window.h"
#include "workspace.h"
#include "layout.h"

void workspace_init(struct saaremaa_workspace *ws, int num) {
    ws->num = num;
    wl_list_init(&ws->windows);
}

void workspace_add_window(struct saaremaa_workspace *ws, struct saaremaa_window *window) {
    wl_list_insert(&ws->windows, &window->link);
}

void workspace_remove_window(struct saaremaa_workspace *ws, struct saaremaa_window *window) {
    (void)ws;
    wl_list_remove(&window->link);
    wl_list_init(&window->link);
}

void workspace_switch(struct saaremaa_server *server, int num) {
    if (num == server->active_workspace) return;

    struct saaremaa_window *window;
    wl_list_for_each(window, &server->workspaces[server->active_workspace].windows, link) {
        if (window->mapped) {
            wlr_scene_node_set_enabled(&window->scene_tree->node, false);
        }
    }

    server->active_workspace = num;

    wl_list_for_each(window, &server->workspaces[server->active_workspace].windows, link) {
        if (window->mapped) {
            wlr_scene_node_set_enabled(&window->scene_tree->node, true);
        }
    }

    layout_arrange(server);

    if (!wl_list_empty(&server->workspaces[num].windows)) {
        struct saaremaa_window *first = wl_container_of(server->workspaces[num].windows.next, first, link);
        window_focus(first);
    } else {
        server->focused_window = NULL;
    }
}

void workspace_move_window(struct saaremaa_server *server, int num) {
    if (!server->focused_window || num == server->active_workspace) return;
    struct saaremaa_window *window = server->focused_window;
    workspace_remove_window(&server->workspaces[window->workspace], window);
    window->workspace = num;
    workspace_add_window(&server->workspaces[num], window);
    layout_arrange(server);
}
