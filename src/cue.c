// TODO: I dont love having gnu source here
// Required for timerfd but memfd was able to be avoided before
#define _GNU_SOURCE
#include "cue.h"
#include "config.h"
#include "sdbus.h"
#include "surface.h"
#include "utils.h"
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include <wayland-client-core.h>
#include <wayland-client.h>

// TODO: Proper Return Codes
// > At the moment everything just returns -1. Not helpful

int main(int argc, char *argv[]) {
  int opt;
  const char *override_config = NULL;
  while ((opt = getopt(argc, argv, "hc:")) != -1) {
    switch (opt) {

    case 'h':
      // TODO: Proper usage printing
      fprintf(stderr, "Usage: %s\n", argv[0]);
      return 1;
    case 'c':
      override_config = optarg;
      break;

    default:
      printf("default");
      break;
    }
  }

  state state = {0};
  const char *config_file = NULL;

  state.config = malloc(sizeof(config));
  if (!state.config) {
    fprintf(stderr, "Could not allocate space for config struct\n");
    return -1;
  }

  if (override_config) {
    config_file = override_config;
  } else {

    // TODO: Add same logic for XDG_CONFIG_HOME
    //  At least personally the XDG var is empty, so not a huge concern for now

    const char *home = getenv("HOME");
    char path[256];
    if (home) {
      snprintf(path, sizeof(path), "%s/.config/cue/config.toml", home);
      if (check_file_access(path) != 0) {
        fprintf(stderr, "Could not access found config at $HOME.\n");
        return -1;
      }
      config_file = path;
    }
  }

  if (config_file) {
    // Load config
    if (load_config_path(state.config, config_file) != 0) {
      fprintf(stderr, "Cue failed to load the config file\n");
      return -1;
    }
    fprintf(stdout, "Config loaded successfully..\n");

  } else {
    fprintf(stderr, "No config file found or supplied. Falling back to default "
                    "configuration.\n");
    apply_default_config(state.config);
  }

  fprintf(stdout, "Config initalised...\n");

  init_surface(&state);

  int res;

  res = sd_bus_open_user(&state.bus);
  if (res < 0) {
    fprintf(stderr, "Failed to open user DBus\n");
    return -1;
  }

  res =
      sd_bus_match_signal(state.bus, NULL, NULL, "/org/mpris/MediaPlayer2",
                          "org.freedesktop.DBus.Properties",
                          "PropertiesChanged", on_player_props_changed, &state);

  if (res < 0) {
    fprintf(stderr, "Failed to match on PropertiesChanged\n");
    return -1;
  }

  state.timerfd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);

  struct pollfd fds[3] = {
      {.fd = wl_display_get_fd(state.display), .events = POLLIN},
      {.fd = sd_bus_get_fd(state.bus), .events = POLLIN},
      {.fd = state.timerfd, .events = POLLIN}};

  fprintf(stdout, "All initalisation passed; Entering polling loop...\n");

  // TODO: In drawer (and maybe persistent) modes, create the surface once at
  // start

  // Main Polling Loop
  while (1) {
    while (wl_display_prepare_read(state.display) != 0) {
      wl_display_dispatch_pending(state.display);
    }
    wl_display_flush(state.display);

    while (sd_bus_process(state.bus, NULL) > 0) {
    }
    fds[1].events = sd_bus_get_events(state.bus);

    if (poll(fds, 3, -1) < 0) {
      wl_display_cancel_read(state.display);
      break;
    }

    // Wayland First

    if (fds[0].revents) {
      wl_display_read_events(state.display);
      wl_display_dispatch_pending(state.display);

    } else {
      wl_display_cancel_read(state.display);
    }

    // DBus
    if (fds[1].revents) {
      while (sd_bus_process(state.bus, NULL) > 0) {
      }
    }

    // Timer
    if (fds[2].revents) {
      uint64_t exp;
      if (read(state.timerfd, &exp, sizeof(exp)) > 0 &&
          state.config->mode == MODE_TIMER) {
        destroy_surface(&state);
      }
    }
  }

  // Cleanup

  destroy_surface(&state);
  close(state.timerfd);
  sd_bus_unref(state.bus);

  if (state.registry) {
    wl_registry_destroy(state.registry);
  }

  wl_display_disconnect(state.display);
  return 0;
}
