#ifndef CUE_H
#define CUE_H

#include "config.h"
#include <systemd/sd-bus.h>

typedef struct {
  config *config;

  struct wl_display *display;
  struct wl_registry *registry;
  sd_bus *bus;
} state;

#endif
