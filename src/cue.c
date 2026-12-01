
#include "cue.h"
#include "config.h"
#include "utils.h"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <systemd/sd-bus.h>
#include <unistd.h>
#include <wayland-client.h>

// TODO: Proper Return Codes
// > At the moment everything just returns -1. Not helpful

static void registry_global() {
  // fprintf(stderr, "TODO: Implement\n");
  // abort();
}

static void registry_global_remove() {}

static const struct wl_registry_listener registry_listener = {
    .global = registry_global,
    .global_remove = registry_global_remove,
};

// fmt: off
// TODO: Remove metadata table
// Metadata Types Structure
//
// mpris:artUrl         (s)
// mpris:length         (x)
// mpris:trackid        (o)
// xesam:album          (s)
// xesam:albumArtist    (as)
// xesam:artist         (as)
// xesam:contentCreated (s)
// xesam:discNumber     (d)
// xesam:genre          (as)
// xesam:lastUsed       (s)
// xesam:title          (s)
// xesam:trackNumber    (d)
// xesam:useCount       (d)
//
// fmt: on
//

static int on_player_props_changed(sd_bus_message *msg, void *data,
                                   sd_bus_error *err) {

  const char *sender = sd_bus_message_get_sender(msg);
  if (sd_bus_message_read(msg, "s", NULL) < 0) {
    fprintf(stderr, "Message could not be read");
    return -1;
  }

  if (sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY, "{sv}") < 0) {
    fprintf(stderr, "Could not enter the container");
    return -1;
  }

  while (sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv") >
         0) {
    const char *property = NULL;

    if (sd_bus_message_read(msg, "s", &property) < 0) {
      fprintf(stderr, "CRASH");
      return -1;
    }

    printf("%s\n", property);

    if (strcmp(property, "PlaybackStatus") == 0) {
      // Playback Update Message
    } else if (strcmp(property, "Metadata") == 0) {
      // New Song / Player Message

      if (sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT, "a{sv}") <
          0) {
        fprintf(stderr, "Failed to enter variant container of metadata");
        return -1;
      }

      if (sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY, "{sv}") < 0) {
        fprintf(stderr, "Failed to enter metadata array");
        return -1;
      }

      int i = 0;
      while (sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv") >
             0) {

        if (sd_bus_message_read(msg, "s", &property) < 0) {
          fprintf(stderr, "Property does not have a string name?\n");
          return -1;
        }

        printf("%d: %s\n", i++, property);

        sd_bus_message_skip(msg, "v");

        if (sd_bus_message_exit_container(msg) < 0) {
          fprintf(stderr, "Could not exit container\n");
          return -1;
        }

        // TODO: Back walk out nested containers
      }
    }
  }

  printf("[%s] Properties Changed\n", sender ? sender : "Unknown");
  return 2;
}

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
    fprintf(stderr, "Failed to match on PropertiesChanged\n");
    return -1;
  }

  // TODO: Timer FD
  struct pollfd fds[2] = {
      {.fd = wl_display_get_fd(state.display), .events = POLLIN},
      {.fd = sd_bus_get_fd(state.bus), .events = POLLIN}};

  fprintf(stdout, "All initalisation passed. Entering polling loop...\n");
  // Main Polling Loop
  while (1) {

    // TODO: Remove
    printf("Config mode value: %s\n", state.config->mode);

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

  // Cleanup
  if (state.registry) {
    wl_registry_destroy(state.registry);
  }

  wl_display_disconnect(state.display);
  return 0;
}
