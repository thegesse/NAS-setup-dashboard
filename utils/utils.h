#ifndef BACKEND_UTILS_H
#define BACKEND_UTILS_H
#include <cjson/cJSON.h>

void log_api(const char *url, const char *method);
void log_backend_line(const char *line);
cJSON *get_backend_logs(void);
#endif
