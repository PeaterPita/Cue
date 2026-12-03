#include "sdbus.h"
#include "src/config.h"
#include "surface.h"
#include <sys/timerfd.h>
#include <systemd/sd-bus.h>

static void set_timer(int timerfd, int ms) {
  printf("Setting the timerfd to %dms\n", ms);
  struct itimerspec its = {
      .it_value = {.tv_sec = ms / 1000, .tv_nsec = (ms % 1000) * 1000000},

      .it_interval = {0}};

  timerfd_settime(timerfd, 0, &its, NULL);
}

static void render_mode(state *state) {

  ensure_surface(state, 100, 100);

  switch (state->config->mode) {

  case MODE_TIMER:
    set_timer(state->timerfd, 5000);
    break;
  case MODE_PERSISTENT:
    break;
  case MODE_DRAWER:
    break;
  }
}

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

int on_player_props_changed(sd_bus_message *msg, void *data,
                            sd_bus_error *err) {

  state *state = data;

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

      render_mode(state);
    }
  }

  printf("[%s] Properties Changed\n", sender ? sender : "Unknown");

  return 2;
}
