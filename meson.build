project('cue', 'c', default_options: ['c_std=c99'], meson_version: '>=1.8.0')
add_project_arguments('-D_POSIX_C_SOURCE=200809L', language: 'c')

wl_mod = import('wayland')

systemd_dep = dependency('libsystemd')
wayland_client_dep = dependency('wayland-client')
wayland_protocol_dep = dependency('wayland-protocols')
wlr_protocols_dep = dependency('wlr-protocols')

wlr_protocols_dir = wlr_protocols_dep.get_variable('pkgdatadir')

layer_shell_xml = wlr_protocols_dir / 'unstable/wlr-layer-shell-unstable-v1.xml'
layer_shell_sources = wl_mod.scan_xml(layer_shell_xml)

xdg_shell_xml = wl_mod.find_protocol('xdg-shell')
xdg_shell_sources = wl_mod.scan_xml(xdg_shell_xml)

executable(
  'cue',
  [
    'src/cue.c',
    'src/config.c',
    'src/surface.c',
    'src/sdbus.c',
    'src/utils.c',

    layer_shell_sources,
    xdg_shell_sources,
  ],
  dependencies: [wayland_client_dep, systemd_dep],
  include_directories: include_directories('./include/'),
  install: true,
)
