#include "utils.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#define BACKEND_LOG_CAPACITY 100
#define BACKEND_LOG_LINE_SIZE 512

static atomic_flag backend_logs_lock = ATOMIC_FLAG_INIT;
static char backend_logs[BACKEND_LOG_CAPACITY][BACKEND_LOG_LINE_SIZE];
static size_t backend_logs_start;
static size_t backend_logs_count;

void log_api(const char *url, const char *method) {
  printf("[API] %s %s\n", method, url);
  fflush(stdout);
}

void log_backend_line(const char *line) {
  if (line == NULL || line[0] == '\0')
    return;

  char entry[BACKEND_LOG_LINE_SIZE];
  size_t content_length = strcspn(line, "\r\n");
  if (content_length == 0)
    return;
  if (content_length >= sizeof(entry))
    content_length = sizeof(entry) - 1;
  memcpy(entry, line, content_length);
  entry[content_length] = '\0';

  while (atomic_flag_test_and_set_explicit(&backend_logs_lock,
                                           memory_order_acquire)) {
  }

  size_t slot;
  if (backend_logs_count < BACKEND_LOG_CAPACITY) {
    slot = (backend_logs_start + backend_logs_count) % BACKEND_LOG_CAPACITY;
    backend_logs_count++;
  } else {
    slot = backend_logs_start;
    backend_logs_start = (backend_logs_start + 1) % BACKEND_LOG_CAPACITY;
  }
  snprintf(backend_logs[slot], BACKEND_LOG_LINE_SIZE, "%s", entry);
  printf("%s\n", entry);
  fflush(stdout);
  atomic_flag_clear_explicit(&backend_logs_lock, memory_order_release);
}

cJSON *get_backend_logs(void) {
  char snapshot[BACKEND_LOG_CAPACITY][BACKEND_LOG_LINE_SIZE];
  size_t count;

  while (atomic_flag_test_and_set_explicit(&backend_logs_lock,
                                           memory_order_acquire)) {
  }
  count = backend_logs_count;
  for (size_t index = 0; index < count; index++) {
    size_t slot = (backend_logs_start + index) % BACKEND_LOG_CAPACITY;
    memcpy(snapshot[index], backend_logs[slot], BACKEND_LOG_LINE_SIZE);
  }
  atomic_flag_clear_explicit(&backend_logs_lock, memory_order_release);

  cJSON *result = cJSON_CreateArray();
  if (result == NULL)
    return NULL;
  for (size_t index = 0; index < count; index++) {
    cJSON *line = cJSON_CreateString(snapshot[index]);
    if (line == NULL || !cJSON_AddItemToArray(result, line)) {
      cJSON_Delete(line);
      cJSON_Delete(result);
      return NULL;
    }
  }
  return result;
}
