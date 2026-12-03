#ifndef SDBUS_H
#define SDBUS_H
#include <systemd/sd-bus-protocol.h>

int on_player_props_changed(sd_bus_message *msg, void *data, sd_bus_error *err);

#endif
