project(
  'saaremaa',
  'c',
  version: '0.1.0',
  license: 'MIT',
  default_options: [
    'c_std=c11',
    'warning_level=2',
    'werror=false',
  ],
)

add_project_arguments(
  '-Wall',
  '-Wextra',
  '-Wno-unused-parameter',
  language: 'c',
)

wlroots = dependency('wlroots', version: '>=0.17.0')
wayland_server = dependency('wayland-server')
xkbcommon = dependency('xkbcommon')
pixman = dependency('pixman-1')

saaremaa_inc = include_directories('src')

saaremaa_sources = files(
  'src/main.c',
  'src/server.c',
  'src/output.c',
  'src/input.c',
  'src/workspace.c',
  'src/layout.c',
  'src/window.c',
  'src/config.c',
  'src/ipc.c',
)

executable(
  'saaremaa',
  saaremaa_sources,
  include_directories: saaremaa_inc,
  dependencies: [wlroots, wayland_server, xkbcommon, pixman],
  install: true,
)

saaremaactl_sources = files(
  'saaremaactl/main.c',
)

executable(
  'saaremaactl',
  saaremaactl_sources,
  install: true,
)

install_man('saaremaa.1')
