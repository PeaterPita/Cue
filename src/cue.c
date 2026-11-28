#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include <poll.h>
#include <stdio.h>
#include <sys/poll.h>
#include <systemd/sd-bus.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include <wayland-client.h>

// TODO: Proper Return Codes
// > At the moment everything just returns -1. Not helpful

typedef struct {
  struct wl_display *display;
  struct wl_registry *registry;
  sd_bus *bus;
} state;

static void registry_global() {
  // fprintf(stderr, "TODO: Implement\n");
  // abort();
}

static void registry_global_remove() {}

static const struct wl_registry_listener registry_listener = {
    .global = registry_global,
    .global_remove = registry_global_remove,
};

static int on_player_props_changed() {

  printf("Properties Changed\n");
  return 2;
}

int main(int argc, char *argv[]) {
  state state = {0};

  state.display = wl_display_connect(NULL);
  if (!state.display) {
    fprintf(stderr, "Failed to connect to the wayland display\n");
    return -1;
  }

  state.registry = wl_display_get_registry(state.display);
  if (!state.registry) {
    fprintf(stderr, "Something went wrong getting the displays registry\n");
    return -1;
  }

  wl_registry_add_listener(state.registry, &registry_listener, NULL);
  wl_display_roundtrip(state.display);

  int res;

  res = sd_bus_open_user(&state.bus);
  if (res < 0) {
    fprintf(stderr, "Failed to open user DBus\n");
    return -1;
  }

  res = sd_bus_match_signal(state.bus, NULL, NULL, "/org/mpris/MediaPlayer2",
                            "org.freedesktop.DBus.Properties",
                            "PropertiesChanged", on_player_props_changed, NULL);

  if (res < 0) {
    fprintf(stderr, "Failed to match on PropertiesChanged");
    return -1;
  }

  struct pollfd fds[2] = {
      {.fd = wl_display_get_fd(state.display), .events = POLLIN},
      {.fd = sd_bus_get_fd(state.bus), .events = POLLIN}};

  // Main Polling Loop
  while (1) {
    while (sd_bus_process(state.bus, NULL) > 0) {
    }
    fds[1].events = sd_bus_get_events(state.bus);

    if (poll(fds, 2, -1) < 0) {
      wl_display_cancel_read(state.display);
      break;
    }

    // Wayland First

    // DBus
    if (fds[1].revents) {
      while (sd_bus_process(state.bus, NULL) > 0) {
      }
    }
  }

  if (state.registry) {
    wl_registry_destroy(state.registry);
  }

  wl_display_disconnect(state.display);
  return 0;
}
