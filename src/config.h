#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
  char *mode;
} config;

int parse_config_line(char *line, config *config);

int load_config_path(config *config, const char *path);

void apply_default_config(config *config);

#endif
