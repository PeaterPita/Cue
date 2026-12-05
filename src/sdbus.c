#include "sdbus.h"
#include "src/config.h"
#include "surface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/timerfd.h>
#include <systemd/sd-bus-protocol.h>
#include <systemd/sd-bus.h>

static void set_timer(int timerfd, int ms) {
  printf("Setting the timerfd to %dms\n", ms);
  struct itimerspec its = {
      .it_value = {.tv_sec = ms / 1000, .tv_nsec = (ms % 1000) * 1000000},

      .it_interval = {0}};

  timerfd_settime(timerfd, 0, &its, NULL);
}

static void render_mode(state *state) {

  printf("Playback Status: %u\n", state->mpris->status);
  printf("ArtUrl %s\n", state->mpris->artUrl);
  ensure_surface(state, 100, 100);

  switch (state->config->mode) {

  case MODE_TIMER:
    set_timer(state->timerfd, state->config->timer_ms);
    break;
  case MODE_PERSISTENT:
    break;
  case MODE_DRAWER:
    break;
  }
}

static int handle_playback_msg(sd_bus_message *msg, mpris *out) {
  const char *status = NULL;

  if (sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT, "s") < 0) {
    fprintf(stderr, "Failed to enter PlaybackStatus\n");
    return -1;
  }

  if (sd_bus_message_read(msg, "s", &status) < 0) {
    fprintf(stderr, "Failed to read property\n");
    return -1;
  }

  if (sd_bus_message_exit_container(msg) < 0) {
    return -1;
  }

  if (strcmp(status, "Playing") == 0) {
    out->status = PBS_PLAYING;
  } else if (strcmp(status, "Paused") == 0) {
    out->status = PBS_PAUSED;
  } else {
    fprintf(stderr, "Unknown playback status\n");
  }

  return 0;
}

static int handle_metadata_msg(sd_bus_message *msg, mpris *out) {
  if (sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT, "a{sv}") < 0) {
    fprintf(stderr, "Failed to enter variant container of metadata\n");
    return -1;
  }

  if (sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY, "{sv}") < 0) {
    fprintf(stderr, "Failed to enter metadata array\n");
    return -1;
  }

  while (sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv") >
         0) {
    const char *property = NULL;
    if (sd_bus_message_read(msg, "s", &property) < 0) {
      fprintf(stderr, "Property does not have a string name?\n");
      return -1;
    }

    // fmt: off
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

    // Handle all properties start
    if (strcmp(property, "mpris:artUrl") == 0) {
      const char *url = NULL;
      if (sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT, "s") < 0) {
        fprintf(stderr, "Failed to enter art container");
        return -1;
      }

      if (sd_bus_message_read(msg, "s", &url) < 0) {
        fprintf(stderr, "Error reading art URL");
        return -1;
      }

      if (sd_bus_message_exit_container(msg) < 0) {
        fprintf(stderr, "Failed to exit");
        return -1;
      }

      snprintf(out->artUrl, sizeof(out->artUrl), "%s", url);

    } else {
      fprintf(stderr, "Unhandled Property: %s\n", property);
    }

    // Handle all properties end

    if (sd_bus_message_skip(msg, "v") < 0) {
      fprintf(stderr, "Erroring trying to skip messages\n");
      return -1;
    }

    if (sd_bus_message_exit_container(msg) < 0) {
      fprintf(stderr, "Could not exit container\n");
      return -1;
    }
  }

  if (sd_bus_message_exit_container(msg) < 0)
    return -1;

  if (sd_bus_message_exit_container(msg) < 0)
    return -1;

  return 0;
}

int on_player_props_changed(sd_bus_message *msg, void *data,
                            sd_bus_error *err) {

  state *state = data;

  if (!state->mpris) {
    fprintf(stderr, "MPRIS object not yet initialised. Creating now...");

    state->mpris = calloc(1, sizeof(mpris));
    if (!state->mpris) {
      fprintf(stderr, "Something went wrong allocating space for MPRIS");
      return -1;
    }
  }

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
      if (handle_playback_msg(msg, state->mpris) < 0) {
        fprintf(stderr, "Failed to properly pass playback object");
        return -1;
      }
    } else if (strcmp(property, "Metadata") == 0) {
      if (handle_metadata_msg(msg, state->mpris) < 0) {
        fprintf(stderr, "Failed to properly pass metadata object");
        return -1;
      }
    }
  }

  printf("[%s] Properties Changed\n", sender ? sender : "Unknown");
  render_mode(state);

  return 2;
}
