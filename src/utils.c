#include <stdio.h>
#include <unistd.h>

int check_file_access(const char *path) {
  if (access(path, R_OK) != 0) {
    fprintf(stderr, "Cannot access file: %s\n", path);
    return 1;
  }
  return 0;
}
