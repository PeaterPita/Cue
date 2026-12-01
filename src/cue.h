#ifndef CUE_H
#define CUE_H

#include "config.h"
#include <stdint.h>
#include <systemd/sd-bus.h>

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
  sd_bus *bus;
} state;

#endif
