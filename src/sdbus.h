#ifndef SDBUS_H
#define SDBUS_H
#include <systemd/sd-bus-protocol.h>

typedef enum {
  PBS_PAUSED = 0,
  PBS_PLAYING

} mpris_enum_status;

typedef struct {
  char title[256];
  char artist[256];
  char album[256];
  char artUrl[256];
  mpris_enum_status status;
  uint64_t length;
} mpris;

int on_player_props_changed(sd_bus_message *msg, void *data, sd_bus_error *err);

#endif
