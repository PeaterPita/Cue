typedef struct {

} config;

int parse_config_line(char *line, config *config);

int load_config_path(config *config, const char *path);
