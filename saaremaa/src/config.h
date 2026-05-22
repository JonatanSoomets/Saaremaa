#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>
#include <xkbcommon/xkbcommon.h>
#include <wlr/types/wlr_keyboard.h>

#define SAAREMAA_MAX_OUTPUTS 16
#define SAAREMAA_MAX_KEYBINDS 128
#define SAAREMAA_MAX_AUTOSTART 32

struct saaremaa_output_config {
    char name[64];
    double scale;
    int refresh;
    bool vrr;
    bool configured;
};

enum saaremaa_action {
    ACTION_NONE,
    ACTION_EXEC,
    ACTION_CLOSE,
    ACTION_FOCUS_LEFT,
    ACTION_FOCUS_RIGHT,
    ACTION_FOCUS_UP,
    ACTION_FOCUS_DOWN,
    ACTION_MOVE_LEFT,
    ACTION_MOVE_RIGHT,
    ACTION_MOVE_UP,
    ACTION_MOVE_DOWN,
    ACTION_WORKSPACE,
    ACTION_MOVE_TO_WORKSPACE,
    ACTION_TOGGLE_FLOAT,
    ACTION_TOGGLE_LAYOUT,
    ACTION_TOGGLE_FULLSCREEN,
};

struct saaremaa_keybind {
    uint32_t modifiers;
    xkb_keysym_t keysym;
    enum saaremaa_action action;
    char arg[256];
};

struct saaremaa_config {
    int gaps;
    int border_width;
    float border_color[4];
    float focus_color[4];
    char font[64];

    bool focus_follows_mouse;
    bool wrap_workspaces;

    struct saaremaa_output_config outputs[SAAREMAA_MAX_OUTPUTS];
    int num_outputs;

    struct saaremaa_keybind keybinds[SAAREMAA_MAX_KEYBINDS];
    int num_keybinds;

    char *autostart[SAAREMAA_MAX_AUTOSTART];
    int num_autostart;

    bool xwayland;
};

void config_load(struct saaremaa_config *config, const char *path);
void config_default(struct saaremaa_config *config);
void config_free(struct saaremaa_config *config);

#endif
