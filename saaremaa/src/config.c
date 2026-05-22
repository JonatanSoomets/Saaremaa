#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <xkbcommon/xkbcommon.h>

#include "config.h"

static void hex_to_float(const char *hex, float color[4]) {
    if (hex[0] == '#') hex++;
    unsigned int r, g, b;
    sscanf(hex, "%02x%02x%02x", &r, &g, &b);
    color[0] = r / 255.0f;
    color[1] = g / 255.0f;
    color[2] = b / 255.0f;
    color[3] = 1.0f;
}

static uint32_t parse_mod(const char *s) {
    if (strcmp(s, "shift") == 0) return WLR_MODIFIER_SHIFT;
    if (strcmp(s, "ctrl") == 0 || strcmp(s, "control") == 0) return WLR_MODIFIER_CTRL;
    if (strcmp(s, "alt") == 0) return WLR_MODIFIER_ALT;
    if (strcmp(s, "super") == 0 || strcmp(s, "mod4") == 0 || strcmp(s, "logo") == 0) return WLR_MODIFIER_LOGO;
    return 0;
}

static uint32_t parse_modifiers(const char *combo) {
    uint32_t mod = 0;
    char buf[256];
    strncpy(buf, combo, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    char *p = buf;
    char *token = strtok_r(p, "+", &p);
    while (token) {
        uint32_t m = parse_mod(token);
        if (m) mod |= m;
        token = strtok_r(NULL, "+", &p);
    }
    return mod;
}

static const char *get_key(const char *combo) {
    const char *last = strrchr(combo, '+');
    return last ? last + 1 : combo;
}

static enum saaremaa_action parse_action(const char *value, char *arg, size_t arg_size) {
    if (strncmp(value, "exec ", 5) == 0) {
        strncpy(arg, value + 5, arg_size - 1);
        arg[arg_size - 1] = '\0';
        return ACTION_EXEC;
    }
    if (strcmp(value, "close") == 0) return ACTION_CLOSE;
    if (strcmp(value, "focus left") == 0) return ACTION_FOCUS_LEFT;
    if (strcmp(value, "focus right") == 0) return ACTION_FOCUS_RIGHT;
    if (strcmp(value, "focus up") == 0) return ACTION_FOCUS_UP;
    if (strcmp(value, "focus down") == 0) return ACTION_FOCUS_DOWN;
    if (strcmp(value, "move left") == 0) return ACTION_MOVE_LEFT;
    if (strcmp(value, "move right") == 0) return ACTION_MOVE_RIGHT;
    if (strcmp(value, "move up") == 0) return ACTION_MOVE_UP;
    if (strcmp(value, "move down") == 0) return ACTION_MOVE_DOWN;
    if (strncmp(value, "workspace ", 10) == 0) {
        strncpy(arg, value + 10, arg_size - 1);
        arg[arg_size - 1] = '\0';
        return ACTION_WORKSPACE;
    }
    if (strncmp(value, "move-to-workspace ", 18) == 0) {
        strncpy(arg, value + 18, arg_size - 1);
        arg[arg_size - 1] = '\0';
        return ACTION_MOVE_TO_WORKSPACE;
    }
    if (strcmp(value, "toggle-float") == 0) return ACTION_TOGGLE_FLOAT;
    if (strcmp(value, "toggle-layout") == 0) return ACTION_TOGGLE_LAYOUT;
    if (strcmp(value, "toggle-fullscreen") == 0) return ACTION_TOGGLE_FULLSCREEN;
    return ACTION_NONE;
}

static char *trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    if (*s == 0) return s;
    char *end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return s;
}

void config_default(struct saaremaa_config *config) {
    memset(config, 0, sizeof(*config));
    config->gaps = 6;
    config->border_width = 2;
    hex_to_float("#8ecae6", config->border_color);
    hex_to_float("#219ebc", config->focus_color);
    strcpy(config->font, "monospace 10");
    config->focus_follows_mouse = true;
    config->wrap_workspaces = false;
    config->xwayland = false;
}

void config_load(struct saaremaa_config *config, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;

    char line[1024];
    char section[64] = "";
    char mod_key[32] = "super";

    while (fgets(line, sizeof(line), f)) {
        char *t = trim(line);
        if (*t == '\0' || *t == '#') continue;

        if (t[0] == '[') {
            char *end = strchr(t, ']');
            if (end) {
                *end = '\0';
                strncpy(section, t + 1, sizeof(section) - 1);
                section[sizeof(section) - 1] = '\0';
            }
            continue;
        }

        char *eq = strchr(t, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = trim(t);
        char *value = trim(eq + 1);

        // Remove quotes from value
        size_t len = strlen(value);
        if (len >= 2 && value[0] == '"' && value[len - 1] == '"') {
            value[len - 1] = '\0';
            value++;
        }

        if (strcmp(section, "general") == 0) {
            if (strcmp(key, "gaps") == 0) config->gaps = atoi(value);
            else if (strcmp(key, "border_width") == 0) config->border_width = atoi(value);
            else if (strcmp(key, "border_color") == 0) hex_to_float(value, config->border_color);
            else if (strcmp(key, "focus_color") == 0) hex_to_float(value, config->focus_color);
            else if (strcmp(key, "font") == 0) strncpy(config->font, value, sizeof(config->font) - 1);
        } else if (strcmp(section, "behavior") == 0) {
            if (strcmp(key, "focus_follows_mouse") == 0) config->focus_follows_mouse = (strcmp(value, "true") == 0);
            else if (strcmp(key, "wrap_workspaces") == 0) config->wrap_workspaces = (strcmp(value, "true") == 0);
        } else if (strncmp(section, "output.", 7) == 0) {
            if (config->num_outputs < SAAREMAA_MAX_OUTPUTS) {
                struct saaremaa_output_config *oc = &config->outputs[config->num_outputs];
                if (!oc->configured) {
                    strncpy(oc->name, section + 7, sizeof(oc->name) - 1);
                    oc->name[sizeof(oc->name) - 1] = '\0';
                    oc->scale = 1.0;
                    oc->configured = true;
                    config->num_outputs++;
                }
                if (strcmp(key, "scale") == 0) oc->scale = atof(value);
                else if (strcmp(key, "refresh") == 0) oc->refresh = atoi(value);
                else if (strcmp(key, "vrr") == 0) oc->vrr = (strcmp(value, "true") == 0);
            }
        } else if (strcmp(section, "keybinds") == 0) {
            if (strcmp(key, "mod") == 0) {
                strncpy(mod_key, value, sizeof(mod_key) - 1);
                mod_key[sizeof(mod_key) - 1] = '\0';
            } else if (config->num_keybinds < SAAREMAA_MAX_KEYBINDS) {
                struct saaremaa_keybind *kb = &config->keybinds[config->num_keybinds];
                char combo[256];
                snprintf(combo, sizeof(combo), "%s", key);
                char *mod_ptr = strstr(combo, "mod+");
                if (mod_ptr == combo) {
                    char replaced[256];
                    snprintf(replaced, sizeof(replaced), "%s+%s", mod_key, combo + 4);
                    snprintf(combo, sizeof(combo), "%s", replaced);
                }
                kb->modifiers = parse_modifiers(combo);
                const char *k = get_key(combo);
                kb->keysym = xkb_keysym_from_name(k, XKB_KEYSYM_NO_FLAGS);
                if (kb->keysym == XKB_KEY_NoSymbol) {
                    kb->keysym = xkb_keysym_from_name(k, XKB_KEYSYM_CASE_INSENSITIVE);
                }
                kb->action = parse_action(value, kb->arg, sizeof(kb->arg));
                if (kb->action != ACTION_NONE) {
                    config->num_keybinds++;
                }
            }
        } else if (strcmp(section, "autostart") == 0) {
            if (strcmp(key, "programs") == 0) {
                // Handle array format roughly
                char *p = value;
                while (*p && config->num_autostart < SAAREMAA_MAX_AUTOSTART) {
                    while (*p && (*p == '[' || *p == ']' || isspace((unsigned char)*p) || *p == ',' || *p == '"')) p++;
                    if (!*p) break;
                    char *start = p;
                    while (*p && *p != '"' && *p != ',') p++;
                    size_t n = p - start;
                    char *prog = malloc(n + 1);
                    if (prog) {
                        strncpy(prog, start, n);
                        prog[n] = '\0';
                        config->autostart[config->num_autostart++] = prog;
                    }
                }
            }
        }
    }
    fclose(f);
}

void config_free(struct saaremaa_config *config) {
    for (int i = 0; i < config->num_autostart; i++) {
        free(config->autostart[i]);
    }
}
