#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/types/wlr_scene.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/util/log.h>

#include "server.h"
#include "window.h"
#include "workspace.h"
#include "layout.h"

static void xdg_toplevel_map(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_window *window = wl_container_of(listener, window, map);
    window->mapped = true;
    window->workspace = window->server->active_workspace;
    workspace_add_window(&window->server->workspaces[window->workspace], window);
    window_focus(window);
    layout_arrange(window->server);
}

static void xdg_toplevel_unmap(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_window *window = wl_container_of(listener, window, unmap);
    window->mapped = false;
    workspace_remove_window(&window->server->workspaces[window->workspace], window);
    if (window->server->focused_window == window) {
        window->server->focused_window = NULL;
    }
    layout_arrange(window->server);
}

static void xdg_toplevel_destroy(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_window *window = wl_container_of(listener, window, destroy);
    window_destroy(window);
}

static void xdg_toplevel_request_move(struct wl_listener *listener, void *data) {
    (void)listener;
    (void)data;
}

static void xdg_toplevel_request_resize(struct wl_listener *listener, void *data) {
    (void)listener;
    (void)data;
}

static void xdg_toplevel_request_maximize(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_window *window = wl_container_of(listener, window, request_maximize);
    wlr_xdg_surface_schedule_configure(window->xdg_toplevel->base);
}

static void xdg_toplevel_request_fullscreen(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_window *window = wl_container_of(listener, window, request_fullscreen);
    wlr_xdg_surface_schedule_configure(window->xdg_toplevel->base);
}

static void xdg_toplevel_set_title(struct wl_listener *listener, void *data) {
    (void)listener;
    (void)data;
}

void window_create(struct saaremaa_server *server, struct wlr_xdg_toplevel *xdg_toplevel) {
    struct saaremaa_window *window = calloc(1, sizeof(*window));
    if (!window) return;

    window->server = server;
    window->xdg_toplevel = xdg_toplevel;
    window->state = WINDOW_STATE_TILED;
    window->workspace = server->active_workspace;
    window->mapped = false;
    window->scene_tree = wlr_scene_xdg_surface_create(&server->scene->tree, xdg_toplevel->base);
    xdg_toplevel->base->data = window->scene_tree;

    for (int i = 0; i < 4; i++) {
        window->border[i] = wlr_scene_rect_create(window->scene_tree, 0, 0, server->config.border_color);
        wlr_scene_node_set_enabled(&window->border[i]->node, true);
    }

    window->map.notify = xdg_toplevel_map;
    wl_signal_add(&xdg_toplevel->base->surface->events.map, &window->map);
    window->unmap.notify = xdg_toplevel_unmap;
    wl_signal_add(&xdg_toplevel->base->surface->events.unmap, &window->unmap);
    window->destroy.notify = xdg_toplevel_destroy;
    wl_signal_add(&xdg_toplevel->events.destroy, &window->destroy);
    window->request_move.notify = xdg_toplevel_request_move;
    wl_signal_add(&xdg_toplevel->events.request_move, &window->request_move);
    window->request_resize.notify = xdg_toplevel_request_resize;
    wl_signal_add(&xdg_toplevel->events.request_resize, &window->request_resize);
    window->request_maximize.notify = xdg_toplevel_request_maximize;
    wl_signal_add(&xdg_toplevel->events.request_maximize, &window->request_maximize);
    window->request_fullscreen.notify = xdg_toplevel_request_fullscreen;
    wl_signal_add(&xdg_toplevel->events.request_fullscreen, &window->request_fullscreen);
    window->set_title.notify = xdg_toplevel_set_title;
    wl_signal_add(&xdg_toplevel->events.set_title, &window->set_title);

    wl_list_insert(&server->windows, &window->link);
}

void window_destroy(struct saaremaa_window *window) {
    if (!window) return;
    wl_list_remove(&window->link);
    wl_list_remove(&window->map.link);
    wl_list_remove(&window->unmap.link);
    wl_list_remove(&window->destroy.link);
    wl_list_remove(&window->request_move.link);
    wl_list_remove(&window->request_resize.link);
    wl_list_remove(&window->request_maximize.link);
    wl_list_remove(&window->request_fullscreen.link);
    wl_list_remove(&window->set_title.link);
    free(window);
}

void window_focus(struct saaremaa_window *window) {
    if (window == NULL) return;
    struct saaremaa_server *server = window->server;
    struct saaremaa_window *prev = server->focused_window;

    if (prev && prev != window) {
        window_set_border(prev, server->config.border_color);
        window_update_borders(prev);
    }

    server->focused_window = window;
    window_set_border(window, server->config.focus_color);
    window_update_borders(window);

    struct wlr_surface *surface = window->xdg_toplevel->base->surface;
    struct wlr_seat *seat = server->seat;
    struct wlr_surface *prev_surface = seat->keyboard_state.focused_surface;
    if (prev_surface == surface) return;

    if (prev_surface) {
        struct wlr_xdg_toplevel *prev_toplevel = wlr_xdg_toplevel_try_from_wlr_surface(prev_surface);
        if (prev_toplevel != NULL) {
            wlr_xdg_toplevel_set_activated(prev_toplevel, false);
        }
    }

    wlr_xdg_toplevel_set_activated(window->xdg_toplevel, true);
    struct wlr_keyboard *keyboard = wlr_seat_get_keyboard(seat);
    if (keyboard) {
        wlr_seat_keyboard_notify_enter(seat, surface, keyboard->keycodes, keyboard->num_keycodes, &keyboard->modifiers);
    } else {
        wlr_seat_keyboard_notify_enter(seat, surface, NULL, 0, NULL);
    }
}

void window_set_tiled(struct saaremaa_window *window) {
    if (window->state == WINDOW_STATE_TILED) return;
    window->state = WINDOW_STATE_TILED;
    window->float_x = window->x;
    window->float_y = window->y;
    window->float_width = window->width;
    window->float_height = window->height;
    wlr_xdg_toplevel_set_resizing(window->xdg_toplevel, false);
    window_update_borders(window);
    layout_arrange(window->server);
}

void window_set_floating(struct saaremaa_window *window) {
    if (window->state == WINDOW_STATE_FLOATING) return;
    window->state = WINDOW_STATE_FLOATING;
    if (window->float_width == 0) window->float_width = window->width ? window->width : 640;
    if (window->float_height == 0) window->float_height = window->height ? window->height : 480;
    if (window->float_x == 0 && window->float_y == 0) {
        window->float_x = window->x;
        window->float_y = window->y;
    }
    window->x = window->float_x;
    window->y = window->float_y;
    window->width = window->float_width;
    window->height = window->float_height;
    wlr_scene_node_set_position(&window->scene_tree->node, window->x, window->y);
    wlr_xdg_toplevel_set_size(window->xdg_toplevel, window->width, window->height);
    window_update_borders(window);
}

void window_close(struct saaremaa_window *window) {
    wlr_xdg_toplevel_send_close(window->xdg_toplevel);
}

void window_set_border(struct saaremaa_window *window, float color[4]) {
    for (int i = 0; i < 4; i++) {
        memcpy(window->border[i]->color, color, sizeof(float) * 4);
    }
}

void window_update_borders(struct saaremaa_window *window) {
    int bw = window->server->config.border_width;
    if (window->state == WINDOW_STATE_FLOATING || window->server->config.gaps == 0) {
        wlr_scene_node_set_enabled(&window->border[0]->node, bw > 0);
        wlr_scene_node_set_enabled(&window->border[1]->node, bw > 0);
        wlr_scene_node_set_enabled(&window->border[2]->node, bw > 0);
        wlr_scene_node_set_enabled(&window->border[3]->node, bw > 0);
        wlr_scene_rect_set_size(window->border[0], window->width, bw);
        wlr_scene_rect_set_size(window->border[1], bw, window->height);
        wlr_scene_rect_set_size(window->border[2], window->width, bw);
        wlr_scene_rect_set_size(window->border[3], bw, window->height);
        wlr_scene_node_set_position(&window->border[0]->node, 0, -bw);
        wlr_scene_node_set_position(&window->border[1]->node, -bw, 0);
        wlr_scene_node_set_position(&window->border[2]->node, 0, window->height);
        wlr_scene_node_set_position(&window->border[3]->node, window->width, 0);
    } else {
        for (int i = 0; i < 4; i++) {
            wlr_scene_node_set_enabled(&window->border[i]->node, false);
        }
    }
}
