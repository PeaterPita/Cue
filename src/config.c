
#include "config.h"
#include "utils.h"
#include <stdio.h>

int parse_config_line(char *line, config *config) { return 1; }

int load_config_path(config *config, const char *path) {

  if (check_file_access(path) != 0)
    return -1;

  FILE *file = fopen(path, "r");
  if (!file) {
    fprintf(stderr, "Something went wrong loading the config file");
    return -1;
  }

  // TODO: Dont like defining how long a line COULD be
  char buf[255];
  int line = 0;
  while (fgets(buf, sizeof(buf), file)) {
    line++;
    if (parse_config_line(buf, config) != 0) {
      fprintf(stderr, "Error parsing config file. Line %d\n", line);
      return -1;
    }
  }

  fclose(file);
  return 0;
}
