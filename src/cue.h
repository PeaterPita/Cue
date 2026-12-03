#ifndef CUE_H
#define CUE_H

#include "config.h"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include <stdint.h>
#include <systemd/sd-bus.h>
#include <wayland-client-protocol.h>

typedef struct {
  char title[256];
  char artist[256];
  char artUrl[256];
  uint64_t length;

} mpris;

typedef struct {
  config *config;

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
