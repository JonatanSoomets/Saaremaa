#ifndef OUTPUT_H
#define OUTPUT_H

#include <wayland-server-core.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_management_v1.h>

struct saaremaa_server;

struct saaremaa_output {
    struct wl_list link;
    struct saaremaa_server *server;
    struct wlr_output *wlr_output;
    struct wlr_scene_output *scene_output;
    struct wl_listener frame;
    struct wl_listener request_state;
    struct wl_listener destroy;

    double scale;
    int refresh;
    bool vrr;
};

void output_create(struct saaremaa_server *server, struct wlr_output *wlr_output);
void output_destroy(struct saaremaa_output *output);
void output_configure(struct saaremaa_output *output);

#endif
