#ifndef CUE_H
#define CUE_H

#include "config.h"
#include "sdbus.h"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include <systemd/sd-bus.h>
#include <wayland-client-protocol.h>

typedef struct {
  config *config;
  mpris *mpris;

  struct wl_display *display;
  struct wl_registry *registry;
  struct wl_compositor *compositor;
  struct wl_shm *shm;
  struct zwlr_layer_shell_v1 *layer_shell;

  struct wl_surface *surface;
  struct zwlr_layer_surface_v1 *layer_surface;

  sd_bus *bus;
  int timerfd;

} state;

#endif
