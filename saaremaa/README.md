# Saaremaa

A simple, lightweight Wayland compositor named after the Estonian island.

## Features

- Tiling window manager with column/row layouts
- 9 workspaces
- Floating window support
- Multi-monitor support
- Configurable via TOML
- Hot-reload ready architecture
- IPC control via `saaremaactl`

## Building

### Dependencies

- `meson`
- `ninja`
- `wlroots` >= 0.17
- `wayland-protocols`
- `wayland-server`
- `wayland-client`
- `libxkbcommon`
- `pixman`

### Arch Linux

```bash
sudo pacman -S meson ninja wlroots wayland-protocols wayland libxkbcommon pixman
meson setup build
ninja -C build
sudo ninja -C build install
```

### Debian / Ubuntu

```bash
sudo apt install meson ninja-build libwlroots-dev wayland-protocols libwayland-dev libxkbcommon-dev libpixman-1-dev
meson setup build
ninja -C build
sudo ninja -C build install
```

### NixOS

```bash
nix-shell -p meson ninja wlroots wayland-protocols wayland libxkbcommon pixman
meson setup build
ninja -C build
```

## Running

### From a TTY

```bash
saaremaa
```

### From a display manager

Create `/usr/share/wayland-sessions/saaremaa.desktop`:

```ini
[Desktop Entry]
Name=Saaremaa
Comment=Simple Wayland compositor
Exec=saaremaa
Type=Application
```

### From `.bash_profile` or similar

```bash
if [ -z "$DISPLAY" ] && [ "$(tty)" = "/dev/tty1" ]; then
    exec saaremaa
fi
```

## Configuration

Create `~/.config/saaremaa/config.toml`:

```toml
[general]
gaps = 6
border_width = 2
border_color = "#8ecae6"
focus_color = "#219ebc"
font = "monospace 10"

[behavior]
focus_follows_mouse = true
wrap_workspaces = false

[output.eDP-1]
scale = 1.5
refresh = 144
vrr = true

[keybinds]
mod = "super"
"mod+Return" = "exec alacritty"
"mod+q" = "close"
"mod+h" = "focus left"
"mod+l" = "focus right"
"mod+shift+h" = "move left"
"mod+shift+l" = "move right"
"mod+1" = "workspace 1"
"mod+shift+1" = "move-to-workspace 1"
"mod+f" = "toggle-float"
"mod+space" = "toggle-layout"

[autostart]
programs = ["waybar", "dunst", "swaybg -i ~/wallpaper.jpg"]
```

## IPC

Saaremaa exposes a Unix socket at `/tmp/saaremaa.sock`.

```bash
saaremaactl list-windows
saaremaactl focus <id>
saaremaactl workspace <n>
```

## License

MIT
