#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <xkbcommon/xkbcommon.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_keyboard.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/log.h>

#include "server.h"
#include "input.h"
#include "window.h"
#include "workspace.h"
#include "layout.h"

static uint32_t get_modifier_mask(const char *mod) {
    if (strcmp(mod, "shift") == 0) return WLR_MODIFIER_SHIFT;
    if (strcmp(mod, "ctrl") == 0 || strcmp(mod, "control") == 0) return WLR_MODIFIER_CTRL;
    if (strcmp(mod, "alt") == 0) return WLR_MODIFIER_ALT;
    if (strcmp(mod, "super") == 0 || strcmp(mod, "mod4") == 0 || strcmp(mod, "logo") == 0) return WLR_MODIFIER_LOGO;
    return 0;
}

static uint32_t parse_modifiers(const char *mods) {
    uint32_t mask = 0;
    char buf[256];
    strncpy(buf, mods, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    char *token = strtok(buf, "+");
    while (token) {
        mask |= get_modifier_mask(token);
        token = strtok(NULL, "+");
    }
    return mask;
}

bool handle_keybinding(struct saaremaa_server *server, xkb_keysym_t sym, uint32_t modifiers) {
    for (int i = 0; i < server->config.num_keybinds; i++) {
        struct saaremaa_keybind *kb = &server->config.keybinds[i];
        if (kb->keysym == sym && kb->modifiers == modifiers) {
            switch (kb->action) {
                case ACTION_EXEC:
                    if (fork() == 0) {
                        execl("/bin/sh", "sh", "-c", kb->arg, NULL);
                        _exit(1);
                    }
                    break;
                case ACTION_CLOSE:
                    if (server->focused_window) {
                        window_close(server->focused_window);
                    }
                    break;
                case ACTION_FOCUS_LEFT: {
                    // Simple focus cycle
                    struct saaremaa_window *w = server->focused_window;
                    if (w) {
                        struct saaremaa_window *candidate = NULL;
                        struct saaremaa_window *win;
                        wl_list_for_each(win, &server->workspaces[server->active_workspace].windows, link) {
                            if (win->mapped && win->x + win->width < w->x) {
                                if (!candidate || win->x > candidate->x) candidate = win;
                            }
                        }
                        if (candidate) window_focus(candidate);
                    }
                    break;
                }
                case ACTION_FOCUS_RIGHT: {
                    struct saaremaa_window *w = server->focused_window;
                    if (w) {
                        struct saaremaa_window *candidate = NULL;
                        struct saaremaa_window *win;
                        wl_list_for_each(win, &server->workspaces[server->active_workspace].windows, link) {
                            if (win->mapped && win->x > w->x + w->width) {
                                if (!candidate || win->x < candidate->x) candidate = win;
                            }
                        }
                        if (candidate) window_focus(candidate);
                    }
                    break;
                }
                case ACTION_FOCUS_UP: {
                    struct saaremaa_window *w = server->focused_window;
                    if (w) {
                        struct saaremaa_window *candidate = NULL;
                        struct saaremaa_window *win;
                        wl_list_for_each(win, &server->workspaces[server->active_workspace].windows, link) {
                            if (win->mapped && win->y + win->height < w->y) {
                                if (!candidate || win->y > candidate->y) candidate = win;
                            }
                        }
                        if (candidate) window_focus(candidate);
                    }
                    break;
                }
                case ACTION_FOCUS_DOWN: {
                    struct saaremaa_window *w = server->focused_window;
                    if (w) {
                        struct saaremaa_window *candidate = NULL;
                        struct saaremaa_window *win;
                        wl_list_for_each(win, &server->workspaces[server->active_workspace].windows, link) {
                            if (win->mapped && win->y > w->y + w->height) {
                                if (!candidate || win->y < candidate->y) candidate = win;
                            }
                        }
                        if (candidate) window_focus(candidate);
                    }
                    break;
                }
                case ACTION_MOVE_LEFT:
                case ACTION_MOVE_RIGHT:
                case ACTION_MOVE_UP:
                case ACTION_MOVE_DOWN:
                    break;
                case ACTION_WORKSPACE: {
                    int ws = atoi(kb->arg) - 1;
                    if (ws >= 0 && ws < 9) workspace_switch(server, ws);
                    break;
                }
                case ACTION_MOVE_TO_WORKSPACE: {
                    int ws = atoi(kb->arg) - 1;
                    if (ws >= 0 && ws < 9 && server->focused_window) {
                        workspace_remove_window(&server->workspaces[server->active_workspace], server->focused_window);
                        server->focused_window->workspace = ws;
                        workspace_add_window(&server->workspaces[ws], server->focused_window);
                        layout_arrange(server);
                    }
                    break;
                }
                case ACTION_TOGGLE_FLOAT:
                    if (server->focused_window) {
                        if (server->focused_window->state == WINDOW_STATE_FLOATING)
                            window_set_tiled(server->focused_window);
                        else
                            window_set_floating(server->focused_window);
                    }
                    break;
                case ACTION_TOGGLE_LAYOUT:
                    layout_toggle(server);
                    break;
                case ACTION_TOGGLE_FULLSCREEN:
                    if (server->focused_window) {
                        bool fs = !server->focused_window->xdg_toplevel->current.fullscreen;
                        wlr_xdg_toplevel_set_fullscreen(server->focused_window->xdg_toplevel, fs);
                    }
                    break;
                default:
                    break;
            }
            return true;
        }
    }
    return false;
}

static void keyboard_handle_modifiers(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_keyboard *keyboard = wl_container_of(listener, keyboard, modifiers);
    wlr_seat_set_keyboard(keyboard->server->seat, keyboard->wlr_keyboard);
    wlr_seat_keyboard_notify_modifiers(keyboard->server->seat, &keyboard->wlr_keyboard->modifiers);
}

static void keyboard_handle_key(struct wl_listener *listener, void *data) {
    struct saaremaa_keyboard *keyboard = wl_container_of(listener, keyboard, key);
    struct saaremaa_server *server = keyboard->server;
    struct wlr_keyboard_key_event *event = data;

    uint32_t keycode = event->keycode + 8;
    const xkb_keysym_t *syms;
    int nsyms = xkb_state_key_get_syms(keyboard->wlr_keyboard->xkb_state, keycode, &syms);

    bool handled = false;
    uint32_t modifiers = wlr_keyboard_get_modifiers(keyboard->wlr_keyboard);
    if (event->state == WL_KEYBOARD_KEY_STATE_PRESSED) {
        for (int i = 0; i < nsyms; i++) {
            if (handle_keybinding(server, syms[i], modifiers)) {
                handled = true;
                break;
            }
        }
    }

    if (!handled) {
        wlr_seat_set_keyboard(server->seat, keyboard->wlr_keyboard);
        wlr_seat_keyboard_notify_key(server->seat, event->time_msec, event->keycode, event->state);
    }
}

static void keyboard_handle_destroy(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_keyboard *keyboard = wl_container_of(listener, keyboard, destroy);
    wl_list_remove(&keyboard->modifiers.link);
    wl_list_remove(&keyboard->key.link);
    wl_list_remove(&keyboard->destroy.link);
    wl_list_remove(&keyboard->link);
    free(keyboard);
}

void keyboard_create(struct saaremaa_server *server, struct wlr_input_device *device) {
    struct saaremaa_keyboard *keyboard = calloc(1, sizeof(*keyboard));
    keyboard->server = server;
    keyboard->wlr_keyboard = wlr_keyboard_from_input_device(device);

    struct xkb_context *context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    struct xkb_keymap *keymap = xkb_keymap_new_from_names(context, NULL, XKB_KEYMAP_COMPILE_NO_FLAGS);
    wlr_keyboard_set_keymap(keyboard->wlr_keyboard, keymap);
    xkb_keymap_unref(keymap);
    xkb_context_unref(context);

    wlr_seat_set_keyboard(server->seat, keyboard->wlr_keyboard);

    keyboard->modifiers.notify = keyboard_handle_modifiers;
    wl_signal_add(&keyboard->wlr_keyboard->events.modifiers, &keyboard->modifiers);
    keyboard->key.notify = keyboard_handle_key;
    wl_signal_add(&keyboard->wlr_keyboard->events.key, &keyboard->key);
    keyboard->destroy.notify = keyboard_handle_destroy;
    wl_signal_add(&device->events.destroy, &keyboard->destroy);

    wl_list_insert(&server->keyboards, &keyboard->link);
}

void server_new_input(struct wl_listener *listener, void *data) {
    struct saaremaa_server *server = wl_container_of(listener, server, new_input);
    struct wlr_input_device *device = data;

    switch (device->type) {
        case WLR_INPUT_DEVICE_KEYBOARD:
            keyboard_create(server, device);
            break;
        case WLR_INPUT_DEVICE_POINTER:
            wlr_cursor_attach_input_device(server->cursor, device);
            break;
        default:
            break;
    }

    uint32_t caps = WL_SEAT_CAPABILITY_POINTER;
    if (!wl_list_empty(&server->keyboards)) {
        caps |= WL_SEAT_CAPABILITY_KEYBOARD;
    }
    wlr_seat_set_capabilities(server->seat, caps);
}

void server_cursor_motion(struct wl_listener *listener, void *data) {
    struct saaremaa_server *server = wl_container_of(listener, server, cursor_motion);
    struct wlr_pointer_motion_event *event = data;
    wlr_cursor_move(server->cursor, &event->pointer->base, event->delta_x, event->delta_y);
    process_cursor_motion(server, event->time_msec);
}

void server_cursor_motion_absolute(struct wl_listener *listener, void *data) {
    struct saaremaa_server *server = wl_container_of(listener, server, cursor_motion_absolute);
    struct wlr_pointer_motion_absolute_event *event = data;
    wlr_cursor_warp_absolute(server->cursor, &event->pointer->base, event->x, event->y);
    process_cursor_motion(server, event->time_msec);
}

static struct saaremaa_window *window_at(struct saaremaa_server *server, double x, double y, double *sx, double *sy) {
    struct saaremaa_window *window;
    wl_list_for_each(window, &server->windows, link) {
        if (!window->mapped) continue;
        if (x >= window->x && x < window->x + window->width &&
            y >= window->y && y < window->y + window->height) {
            if (sx) *sx = x - window->x;
            if (sy) *sy = y - window->y;
            return window;
        }
    }
    return NULL;
}

void server_cursor_button(struct wl_listener *listener, void *data) {
    struct saaremaa_server *server = wl_container_of(listener, server, cursor_button);
    struct wlr_pointer_button_event *event = data;
    wlr_seat_pointer_notify_button(server->seat, event->time_msec, event->button, event->state);

    if (event->state == WLR_BUTTON_RELEASED) {
        return;
    }

    double sx, sy;
    struct saaremaa_window *window = window_at(server, server->cursor->x, server->cursor->y, &sx, &sy);
    if (window && window != server->focused_window) {
        window_focus(window);
    }
}

void server_cursor_axis(struct wl_listener *listener, void *data) {
    struct saaremaa_server *server = wl_container_of(listener, server, cursor_axis);
    struct wlr_pointer_axis_event *event = data;
    wlr_seat_pointer_notify_axis(server->seat, event->time_msec, event->orientation, event->delta, event->delta_discrete, event->source);
}

void server_cursor_frame(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_server *server = wl_container_of(listener, server, cursor_frame);
    wlr_seat_pointer_notify_frame(server->seat);
}

void process_cursor_motion(struct saaremaa_server *server, uint32_t time) {
    double sx, sy;
    struct wlr_seat *seat = server->seat;
    struct wlr_surface *surface = NULL;

    struct saaremaa_window *window = window_at(server, server->cursor->x, server->cursor->y, &sx, &sy);
    if (window) {
        surface = window->xdg_toplevel->base->surface;
    }

    if (surface) {
        wlr_seat_pointer_notify_enter(seat, surface, sx, sy);
        wlr_seat_pointer_notify_motion(seat, time, sx, sy);
    } else {
        wlr_xcursor_manager_set_cursor_image(server->cursor_mgr, "left_ptr", server->cursor);
        wlr_seat_pointer_clear_focus(seat);
    }

    if (server->config.focus_follows_mouse && window && window != server->focused_window) {
        window_focus(window);
    }
}

void process_cursor_move(struct saaremaa_server *server, uint32_t time) {
    (void)server;
    (void)time;
}
