#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>
typedef enum { MODE_TIMER, MODE_PERSISTENT, MODE_DRAWER } config_mode;

typedef struct {
  config_mode mode;
  int timer_ms;
} config;

int parse_config_line(char *line, config *config);

int load_config_path(config *config, const char *path);

void apply_default_config(config *config);

#endif
