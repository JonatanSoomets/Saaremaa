#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_scene.h>
#include <wlr/util/log.h>

#include "server.h"
#include "output.h"

static void output_frame(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_output *output = wl_container_of(listener, output, frame);
    wlr_scene_output_commit(output->scene_output, NULL);
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    wlr_scene_output_send_frame_done(output->scene_output, &now);
}

static void output_request_state(struct wl_listener *listener, void *data) {
    struct saaremaa_output *output = wl_container_of(listener, output, request_state);
    const struct wlr_output_event_request_state *event = data;
    wlr_output_commit_state(output->wlr_output, event->state);
}

static void output_handle_destroy(struct wl_listener *listener, void *data) {
    (void)data;
    struct saaremaa_output *output = wl_container_of(listener, output, destroy);
    wl_list_remove(&output->link);
    wl_list_remove(&output->frame.link);
    wl_list_remove(&output->request_state.link);
    wl_list_remove(&output->destroy.link);
    free(output);
}

void output_create(struct saaremaa_server *server, struct wlr_output *wlr_output) {
    struct saaremaa_output *output = calloc(1, sizeof(*output));
    if (!output) return;

    output->server = server;
    output->wlr_output = wlr_output;
    output->scale = 1.0;
    output->refresh = 0;
    output->vrr = false;

    for (int i = 0; i < server->config.num_outputs; i++) {
        if (strcmp(server->config.outputs[i].name, wlr_output->name) == 0) {
            output->scale = server->config.outputs[i].scale;
            output->refresh = server->config.outputs[i].refresh;
            output->vrr = server->config.outputs[i].vrr;
            break;
        }
    }

    wlr_output_init_render(wlr_output, server->allocator, server->renderer);

    struct wlr_output_state state;
    wlr_output_state_init(&state);
    wlr_output_state_set_enabled(&state, true);
    wlr_output_state_set_scale(&state, output->scale);
    if (output->refresh > 0) {
        wlr_output_state_set_custom_mode(&state, wlr_output->width, wlr_output->height, output->refresh * 1000);
    }
    if (output->vrr) {
        wlr_output_state_set_adaptive_sync_enabled(&state, true);
    }
    wlr_output_commit_state(wlr_output, &state);
    wlr_output_state_finish(&state);

    struct wlr_output_layout_output *loutput = wlr_output_layout_add_auto(server->output_layout, wlr_output);
    output->scene_output = wlr_scene_output_create(server->scene, wlr_output);
    wlr_scene_output_layout_add_output(server->scene_layout, loutput, output->scene_output);

    output->frame.notify = output_frame;
    wl_signal_add(&wlr_output->events.frame, &output->frame);
    output->request_state.notify = output_request_state;
    wl_signal_add(&wlr_output->events.request_state, &output->request_state);
    output->destroy.notify = output_handle_destroy;
    wl_signal_add(&wlr_output->events.destroy, &output->destroy);

    wl_list_insert(&server->outputs, &output->link);
}

void output_destroy(struct saaremaa_output *output) {
    wl_list_remove(&output->link);
    wl_list_remove(&output->frame.link);
    wl_list_remove(&output->request_state.link);
    wl_list_remove(&output->destroy.link);
    free(output);
}
