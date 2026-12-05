#include "config.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <toml-c.h>

int config_parse_mode(char *val, config_mode *mode) {
  if (val == NULL) {
    fprintf(stderr, "Trying to parse a null value\n");
    return -1;
  }

  if (strcmp(val, "timer") == 0 || strcmp(val, "default") == 0) {
    *mode = MODE_TIMER;
  } else if (strcmp(val, "persistent") == 0) {
    *mode = MODE_PERSISTENT;
  } else if (strcmp(val, "drawer") == 0) {
    *mode = MODE_DRAWER;
  } else {
    fprintf(stderr, "Unknown Value supplied to mode: %s", val);
    return -1;
  }

  return 0;
}

// TODO: Fill in the rest of default configuration
void apply_default_config(config *cfg) {
  if (!cfg) {
    fprintf(stderr, "Config is not initalised\n");
    return;
  }

  memset(cfg, 0, sizeof(*cfg));

  cfg->mode = MODE_TIMER;
  cfg->timer_ms = 5000;
}

// TODO: Properly apply TOML config overlay
int apply_config(config *config, toml_table_t *config_root) {

  toml_value_t res;

  if ((res = toml_table_string(config_root, "mode")).ok) {
    if (config_parse_mode(res.u.s, &config->mode) != 0) {
      fprintf(stderr, "Error parsing supplied mode option");
      return -1;
    }
  }

  if ((res = toml_table_int(config_root, "timer_duration")).ok) {
    if (res.u.i < 0) {
      fprintf(stderr, "Timer duration cannot be less than 0");
      return -1;
    }
    config->timer_ms = res.u.i;
  }

  return 0;
}

int load_config_path(config *config, const char *path) {

  if (check_file_access(path) != 0)
    return -1;

  FILE *file = fopen(path, "r");
  if (!file) {
    fprintf(stderr, "Something went wrong loading the config file\n");
    return -1;
  }

  char errbuf[255];
  toml_table_t *config_root = toml_parse_file(file, errbuf, sizeof(errbuf));
  fclose(file);

  if (!config_root) {
    fprintf(stderr, "Error parsing config file: %s\n%s\n", path, errbuf);
  }

  fprintf(stdout,
          "Initalising config object with defaults. Ready for overlay\n");
  apply_default_config(config);

  if (apply_config(config, config_root) != 0) {
    fprintf(stderr, "An Error occured whilst applying the config file");
    return -1;
  }

  toml_free(config_root);
  return 0;
}
