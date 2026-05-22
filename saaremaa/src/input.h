#ifndef INPUT_H
#define INPUT_H

#include <wayland-server-core.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_keyboard.h>

struct saaremaa_server;

struct saaremaa_keyboard {
    struct wl_list link;
    struct saaremaa_server *server;
    struct wlr_keyboard *wlr_keyboard;
    struct wl_listener modifiers;
    struct wl_listener key;
    struct wl_listener destroy;
};

void server_new_input(struct wl_listener *listener, void *data);
void keyboard_create(struct saaremaa_server *server, struct wlr_input_device *device);
bool handle_keybinding(struct saaremaa_server *server, xkb_keysym_t sym, uint32_t modifiers);

void server_cursor_motion(struct wl_listener *listener, void *data);
void server_cursor_motion_absolute(struct wl_listener *listener, void *data);
void server_cursor_button(struct wl_listener *listener, void *data);
void server_cursor_axis(struct wl_listener *listener, void *data);
void server_cursor_frame(struct wl_listener *listener, void *data);
void process_cursor_move(struct saaremaa_server *server, uint32_t time);
void process_cursor_motion(struct saaremaa_server *server, uint32_t time);

#endif
