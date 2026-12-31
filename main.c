#ifndef _WIN32
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#endif

#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

#include <microhttpd.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "Api/routers/router.h"
#include "utils/utils.h"

#define PORT 80
#define MAX_BODY_SIZE (1024U * 1024U)
#define UI_DIST_DIR "Ui/server-guide-ui/dist"

typedef struct {
  char *data;
  size_t size;
  bool too_large;
  bool out_of_memory;
} RequestBuffer;

static volatile sig_atomic_t running = 1;

#ifdef _WIN32
static BOOL WINAPI handle_console_signal(DWORD signal_number) {
  switch (signal_number) {
  case CTRL_C_EVENT:
  case CTRL_BREAK_EVENT:
  case CTRL_CLOSE_EVENT:
  case CTRL_LOGOFF_EVENT:
  case CTRL_SHUTDOWN_EVENT:
    running = 0;
    return TRUE;
  default:
    return FALSE;
  }
}
#else
static void handle_signal(int signal_number) {
  (void)signal_number;
  running = 0;
}
#endif

static bool ensure_user_profile(void) {
  FILE *existing = fopen("Ressources/user/profile.json", "rb");
  if (existing != NULL) {
    fclose(existing);
    return true;
  }

  FILE *template = fopen("Ressources/user/profile.example.json", "rb");
  if (template == NULL)
    return false;
  FILE *profile = fopen("Ressources/user/profile.json", "wb");
  if (profile == NULL) {
    fclose(template);
    return false;
  }

  char buffer[4096];
  bool ok = true;
  size_t bytes_read;
  while ((bytes_read = fread(buffer, 1, sizeof(buffer), template)) > 0) {
    if (fwrite(buffer, 1, bytes_read, profile) != bytes_read) {
      ok = false;
      break;
    }
  }
  if (ferror(template) != 0)
    ok = false;
  if (fclose(template) != 0)
    ok = false;
  if (fclose(profile) != 0)
    ok = false;
  if (!ok)
    remove("Ressources/user/profile.json");
  return ok;
}

static enum MHD_Result append_body(RequestBuffer *buffer, const char *data,
                                   size_t size) {
  if (buffer->too_large || size > MAX_BODY_SIZE - buffer->size) {
    buffer->too_large = true;
    return MHD_YES;
  }

  char *new_data = realloc(buffer->data, buffer->size + size + 1);
  if (new_data == NULL) {
    buffer->out_of_memory = true;
    return MHD_YES;
  }

  buffer->data = new_data;
  memcpy(buffer->data + buffer->size, data, size);
  buffer->size += size;
  buffer->data[buffer->size] = '\0';
  return MHD_YES;
}

static enum MHD_Result queue_response(struct MHD_Connection *connection,
                                      HTTP_response result) {
  const char *source_body = result.body != NULL ? result.body : "";
  char *body = strdup(source_body);
  if (result.body_owned)
    free((void *)result.body);
  if (body == NULL)
    return MHD_NO;

  size_t body_size = strlen(body);
  struct MHD_Response *response = MHD_create_response_from_buffer(
      body_size, (void *)body, MHD_RESPMEM_MUST_COPY);
  free(body);
  if (response == NULL)
    return MHD_NO;

  if (body_size > 0 &&
      MHD_add_response_header(response, MHD_HTTP_HEADER_CONTENT_TYPE,
                              "application/json; charset=utf-8") != MHD_YES) {
    MHD_destroy_response(response);
    return MHD_NO;
  }

  enum MHD_Result queued =
      MHD_queue_response(connection, (unsigned int)result.status, response);
  MHD_destroy_response(response);
  return queued;
}

static bool is_spa_route(const char *url) {
  return strcmp(url, "/") == 0 || strcmp(url, "/install") == 0 ||
         strcmp(url, "/dashboard") == 0 || strcmp(url, "/logs") == 0 ||
         strcmp(url, "/documentation") == 0;
}

static bool is_safe_asset_path(const char *url) {
  if (url == NULL || strncmp(url, "/assets/", 8) != 0)
    return false;

  const char *relative_path = url + 1;
  const char *segment_start = relative_path;
  for (const char *cursor = relative_path;; cursor++) {
    unsigned char character = (unsigned char)*cursor;
    if (character == '/' || character == '\0') {
      size_t segment_size = (size_t)(cursor - segment_start);
      if (segment_size == 0 ||
          (segment_size == 2 && segment_start[0] == '.' &&
           segment_start[1] == '.'))
        return false;
      if (character == '\0')
        return true;
      segment_start = cursor + 1;
      continue;
    }
    if (!((character >= 'a' && character <= 'z') ||
          (character >= 'A' && character <= 'Z') ||
          (character >= '0' && character <= '9') || character == '.' ||
          character == '_' || character == '-'))
      return false;
  }
}

static const char *content_type_for_path(const char *path) {
  const char *extension = strrchr(path, '.');
  if (extension == NULL)
    return "application/octet-stream";
  if (strcmp(extension, ".html") == 0)
    return "text/html; charset=utf-8";
  if (strcmp(extension, ".js") == 0)
    return "text/javascript; charset=utf-8";
  if (strcmp(extension, ".css") == 0)
    return "text/css; charset=utf-8";
  if (strcmp(extension, ".svg") == 0)
    return "image/svg+xml";
  if (strcmp(extension, ".png") == 0)
    return "image/png";
  if (strcmp(extension, ".ico") == 0)
    return "image/x-icon";
  if (strcmp(extension, ".woff2") == 0)
    return "font/woff2";
  return "application/octet-stream";
}

static enum MHD_Result queue_static_file(struct MHD_Connection *connection,
                                         const char *url) {
  const char *relative_path = NULL;
  if (is_spa_route(url))
    relative_path = "index.html";
  else if (strcmp(url, "/favicon.ico") == 0)
    relative_path = "favicon.ico";
  else if (is_safe_asset_path(url))
    relative_path = url + 1;

  if (relative_path == NULL)
    return queue_response(
        connection,
        http_json_response("{\"error\":\"not found\"}",
                           MHD_HTTP_NOT_FOUND));

  char file_path[512];
  int path_length = snprintf(file_path, sizeof(file_path), "%s/%s",
                             UI_DIST_DIR, relative_path);
  if (path_length < 0 || (size_t)path_length >= sizeof(file_path))
    return MHD_NO;

  FILE *file = fopen(file_path, "rb");
  if (file == NULL)
    return queue_response(
        connection,
        http_json_response(
            "{\"error\":\"UI build files not found; build the frontend first\"}",
            MHD_HTTP_NOT_FOUND));

  if (fseek(file, 0, SEEK_END) != 0) {
    fclose(file);
    return MHD_NO;
  }
  long file_size = ftell(file);
  if (file_size < 0 || fseek(file, 0, SEEK_SET) != 0) {
    fclose(file);
    return MHD_NO;
  }

  void *file_data = malloc(file_size > 0 ? (size_t)file_size : 1);
  if (file_data == NULL) {
    fclose(file);
    return MHD_NO;
  }
  size_t bytes_read = fread(file_data, 1, (size_t)file_size, file);
  bool read_failed = ferror(file) != 0 || bytes_read != (size_t)file_size;
  fclose(file);
  if (read_failed) {
    free(file_data);
    return MHD_NO;
  }

  struct MHD_Response *response = MHD_create_response_from_buffer(
      (size_t)file_size, file_data, MHD_RESPMEM_MUST_FREE);
  if (response == NULL) {
    free(file_data);
    return MHD_NO;
  }
  if (MHD_add_response_header(response, MHD_HTTP_HEADER_CONTENT_TYPE,
                              content_type_for_path(relative_path)) != MHD_YES) {
    MHD_destroy_response(response);
    return MHD_NO;
  }

  enum MHD_Result queued =
      MHD_queue_response(connection, MHD_HTTP_OK, response);
  MHD_destroy_response(response);
  return queued;
}

static enum MHD_Result
default_handler(void *cls, struct MHD_Connection *connection, const char *url,
                const char *method, const char *version,
                const char *upload_data, size_t *upload_data_size,
                void **connection_context) {
  (void)cls;
  (void)version;

  if (url == NULL || method == NULL || upload_data_size == NULL ||
      connection_context == NULL)
    return MHD_NO;

  RequestBuffer *buffer = *connection_context;
  if (buffer == NULL) {
    buffer = calloc(1, sizeof(*buffer));
    if (buffer == NULL)
      return MHD_NO;
    *connection_context = buffer;
    return MHD_YES;
  }

  if (*upload_data_size > 0) {
    enum MHD_Result appended =
        append_body(buffer, upload_data, *upload_data_size);
    *upload_data_size = 0;
    return appended;
  }

  log_api(url, method);
  if (buffer->too_large)
    return queue_response(
        connection,
        (HTTP_response){.body = "{\"error\":\"request body too large\"}",
                        .status = 413});

  if (buffer->out_of_memory)
    return queue_response(
        connection,
        (HTTP_response){.body = "{\"error\":\"could not read request body\"}",
                        .status = MHD_HTTP_INTERNAL_SERVER_ERROR});

  if (strncmp(url, "/api/", 5) == 0 || strcmp(url, "/api") == 0) {
    HTTP_response result =
        api_router(url, method, buffer->data != NULL ? buffer->data : "");
    return queue_response(connection, result);
  }
  if (strcmp(method, "GET") != 0)
    return queue_response(
        connection,
        http_json_response("{\"error\":\"method not allowed\"}",
                           MHD_HTTP_METHOD_NOT_ALLOWED));
  return queue_static_file(connection, url);
}

static void request_completed(void *cls, struct MHD_Connection *connection,
                              void **connection_context,
                              enum MHD_RequestTerminationCode code) {
  (void)cls;
  (void)connection;
  (void)code;

  if (connection_context == NULL || *connection_context == NULL)
    return;

  RequestBuffer *buffer = *connection_context;
  free(buffer->data);
  free(buffer);
  *connection_context = NULL;
}

int main(void) {
  if (!ensure_user_profile()) {
    fprintf(stderr, "Could not initialize Ressources/user/profile.json.\n");
    return EXIT_FAILURE;
  }

#ifdef _WIN32
  if (!SetConsoleCtrlHandler(handle_console_signal, TRUE)) {
    fprintf(stderr, "Could not register console shutdown handler.\n");
    return EXIT_FAILURE;
  }
#else
  struct sigaction action = {.sa_handler = handle_signal};
  sigemptyset(&action.sa_mask);
  if (sigaction(SIGINT, &action, NULL) == -1 ||
      sigaction(SIGTERM, &action, NULL) == -1) {
    perror("sigaction failed");
    return EXIT_FAILURE;
  }
#endif

  struct sockaddr_in bind_address = {0};
  bind_address.sin_family = AF_INET;
  bind_address.sin_port = htons(PORT);
  bind_address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  struct MHD_Daemon *daemon = MHD_start_daemon(
      MHD_USE_INTERNAL_POLLING_THREAD, PORT, NULL, NULL, &default_handler, NULL,
      MHD_OPTION_SOCK_ADDR, (struct sockaddr *)&bind_address,
      MHD_OPTION_NOTIFY_COMPLETED, &request_completed, NULL,
      MHD_OPTION_CONNECTION_TIMEOUT, 30U, MHD_OPTION_END);
  if (daemon == NULL) {
    fprintf(stderr,
            "Could not start the dashboard API server on port %d. Check that "
            "port 80 is available and the process can bind to it.\n",
            PORT);
    return EXIT_FAILURE;
  }

  printf("Crow Server Setup listening at http://crow-server-setup.local\n");
  printf("Press Ctrl+C to stop the server.\n");
  while (running) {
#ifdef _WIN32
    Sleep(200);
#else
    struct timespec delay = {.tv_sec = 0, .tv_nsec = 200000000L};
    nanosleep(&delay, NULL);
#endif
  }

  MHD_stop_daemon(daemon);
  return EXIT_SUCCESS;
}
