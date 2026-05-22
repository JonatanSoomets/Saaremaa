#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_scene.h>

#include "server.h"
#include "window.h"
#include "layout.h"

static bool layout_is_columns = true;

void layout_arrange(struct saaremaa_server *server) {
    for (int i = 0; i < 9; i++) {
        layout_arrange_workspace(server, i);
    }
}

void layout_toggle(struct saaremaa_server *server) {
    layout_is_columns = !layout_is_columns;
    layout_arrange(server);
}

void layout_arrange_workspace(struct saaremaa_server *server, int ws_num) {
    struct saaremaa_workspace *ws = &server->workspaces[ws_num];
    int count = 0;
    struct saaremaa_window *window;
    wl_list_for_each(window, &ws->windows, link) {
        if (window->mapped && window->state == WINDOW_STATE_TILED) {
            count++;
        }
    }
    if (count == 0) return;

    // Get output geometry from first output for simplicity
    struct saaremaa_output *output;
    struct wlr_box box = {0};
    wl_list_for_each(output, &server->outputs, link) {
        wlr_output_layout_get_box(server->output_layout, output->wlr_output, &box);
        break;
    }
    if (box.width == 0 || box.height == 0) return;

    int gaps = server->config.gaps;
    int bw = server->config.border_width;
    int usable_w = box.width - gaps * 2;
    int usable_h = box.height - gaps * 2;

    if (layout_is_columns) {
        int col_w = usable_w / count;
        int extra = usable_w % count;
        int x = gaps;
        int i = 0;
        wl_list_for_each(window, &ws->windows, link) {
            if (!window->mapped || window->state != WINDOW_STATE_TILED) continue;
            int w = col_w + (i == count - 1 ? extra : 0);
            window->x = x;
            window->y = gaps;
            window->width = w - gaps;
            window->height = usable_h;
            wlr_scene_node_set_position(&window->scene_tree->node, window->x, window->y);
            wlr_xdg_toplevel_set_size(window->xdg_toplevel, window->width, window->height);
            window_update_borders(window);
            x += w;
            i++;
        }
    } else {
        int row_h = usable_h / count;
        int extra = usable_h % count;
        int y = gaps;
        int i = 0;
        wl_list_for_each(window, &ws->windows, link) {
            if (!window->mapped || window->state != WINDOW_STATE_TILED) continue;
            int h = row_h + (i == count - 1 ? extra : 0);
            window->x = gaps;
            window->y = y;
            window->width = usable_w;
            window->height = h - gaps;
            wlr_scene_node_set_position(&window->scene_tree->node, window->x, window->y);
            wlr_xdg_toplevel_set_size(window->xdg_toplevel, window->width, window->height);
            window_update_borders(window);
            y += h;
            i++;
        }
    }
}
