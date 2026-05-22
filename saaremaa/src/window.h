#ifndef WINDOW_H
#define WINDOW_H

#include <wayland-server-core.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/types/wlr_scene.h>

struct saaremaa_server;

enum saaremaa_window_state {
    WINDOW_STATE_TILED,
    WINDOW_STATE_FLOATING,
};

struct saaremaa_window {
    struct wl_list link;
    struct saaremaa_server *server;
    struct wlr_xdg_toplevel *xdg_toplevel;
    struct wlr_scene_tree *scene_tree;
    struct wlr_scene_rect *border[4];

    struct wl_listener map;
    struct wl_listener unmap;
    struct wl_listener destroy;
    struct wl_listener request_move;
    struct wl_listener request_resize;
    struct wl_listener request_maximize;
    struct wl_listener request_fullscreen;
    struct wl_listener set_title;

    int workspace;
    enum saaremaa_window_state state;
    bool mapped;
    int x, y, width, height;
    int float_x, float_y, float_width, float_height;
};

void window_create(struct saaremaa_server *server, struct wlr_xdg_toplevel *xdg_toplevel);
void window_destroy(struct saaremaa_window *window);
void window_focus(struct saaremaa_window *window);
void window_set_tiled(struct saaremaa_window *window);
void window_set_floating(struct saaremaa_window *window);
void window_close(struct saaremaa_window *window);
void window_set_border(struct saaremaa_window *window, float color[4]);
void window_update_borders(struct saaremaa_window *window);

#endif
