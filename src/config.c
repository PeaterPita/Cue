#include "config.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <toml-c.h>

// TODO: Fill in the rest of default configuration
void apply_default_config(config *cfg) {
  if (!cfg) {
    fprintf(stderr, "Config is not initalised\n");
    return;
  }

  memset(cfg, 0, sizeof(*cfg));

  // TODO: strdup helper? Currently using toml-c impl
  cfg->mode = STRDUP("timer");
}

// TODO: Properly apply TOML config overlay
int apply_config(config *config, toml_table_t *config_root) {

  toml_value_t res;

  if ((res = toml_table_string(config_root, "mode")).ok &&
      (config->mode = malloc(res.u.sl + 1))) {
    memcpy(config->mode, res.u.s, res.u.sl + 1);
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
