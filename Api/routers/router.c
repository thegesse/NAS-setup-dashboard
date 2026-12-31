#include "router.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include <cjson/cJSON.h>
#include <microhttpd.h>

#include "../handlers/handlers.h"
#include "../../utils/utils.h"

static bool route_matches(const char *url, const char *prefix) {
  if (url == NULL || prefix == NULL)
    return false;

  size_t prefix_size = strlen(prefix);
  size_t url_size = strlen(url);
  return url_size >= prefix_size && strncmp(url, prefix, prefix_size) == 0 &&
         (url_size == prefix_size || url[prefix_size] == '/');
}

static bool parse_service_id(const char *text, int *service_id) {
  if (text == NULL || text[0] == '\0' || service_id == NULL)
    return false;
  for (const char *cursor = text; *cursor != '\0'; cursor++) {
    if (*cursor < '0' || *cursor > '9')
      return false;
  }

  errno = 0;
  char *end = NULL;
  long parsed = strtol(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0' || parsed <= 0 ||
      parsed > INT_MAX)
    return false;
  *service_id = (int)parsed;
  return true;
}

HTTP_response api_router(const char *url, const char *method,
                         const char *body) {
  if (url == NULL || method == NULL)
    return http_json_response("{\"error\":\"invalid request\"}",
                              MHD_HTTP_BAD_REQUEST);

  if (route_matches(url, "/api/v1/health"))
    return health_router(url, method);
  if (route_matches(url, "/api/v1/logs"))
    return logs_router(url, method);
  if (route_matches(url, "/api/v1/services"))
    return service_router(url, method, body);
  if (route_matches(url, "/api/v1/connections/ssh"))
    return ssh_check_router(url, method, body);
  if (route_matches(url, "/api/v1/setups"))
    return setup_router(url, method, body);

  return http_json_response("{\"error\":\"not found\"}",
                            MHD_HTTP_NOT_FOUND);
}

HTTP_response health_router(const char *url, const char *method) {
  if (url == NULL || strcmp(url, "/api/v1/health") != 0)
    return http_json_response("{\"error\":\"not found\"}",
                              MHD_HTTP_NOT_FOUND);
  if (method == NULL || strcmp(method, "GET") != 0)
    return http_json_response("{\"error\":\"method not allowed\"}",
                              MHD_HTTP_METHOD_NOT_ALLOWED);
  return http_json_response("{\"status\":\"ok\"}", MHD_HTTP_OK);
}

HTTP_response logs_router(const char *url, const char *method) {
  if (url == NULL || strcmp(url, "/api/v1/logs") != 0)
    return http_json_response("{\"error\":\"not found\"}",
                              MHD_HTTP_NOT_FOUND);
  if (method == NULL || strcmp(method, "GET") != 0)
    return http_json_response("{\"error\":\"method not allowed\"}",
                              MHD_HTTP_METHOD_NOT_ALLOWED);

  cJSON *logs = get_backend_logs();
  char *body = logs != NULL ? cJSON_PrintUnformatted(logs) : NULL;
  cJSON_Delete(logs);
  if (body == NULL)
    return http_json_response("{\"error\":\"could not load backend logs\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  return (HTTP_response){.body = body,
                         .status = MHD_HTTP_OK,
                         .body_owned = true};
}

HTTP_response ssh_check_router(const char *url, const char *method,
                               const char *body) {
  if (url == NULL)
    return http_json_response("{\"error\":\"invalid request\"}",
                              MHD_HTTP_BAD_REQUEST);

  if (strcmp(url, "/api/v1/connections/ssh") == 0) {
    if (method == NULL || strcmp(method, "GET") != 0)
      return http_json_response("{\"error\":\"method not allowed\"}",
                                MHD_HTTP_METHOD_NOT_ALLOWED);
    return get_server_url_handler();
  }
  if (strcmp(url, "/api/v1/connections/ssh/save") == 0) {
    if (method == NULL || strcmp(method, "POST") != 0)
      return http_json_response("{\"error\":\"method not allowed\"}",
                                MHD_HTTP_METHOD_NOT_ALLOWED);
    return add_server_url_handler(body);
  }
  if (strcmp(url, "/api/v1/connections/ssh/check") == 0) {
    if (method == NULL || strcmp(method, "POST") != 0)
      return http_json_response("{\"error\":\"method not allowed\"}",
                                MHD_HTTP_METHOD_NOT_ALLOWED);
    return ssh_check_handler(body);
  }
  return http_json_response("{\"error\":\"not found\"}",
                            MHD_HTTP_NOT_FOUND);
}

HTTP_response service_router(const char *url, const char *method,
                             const char *body) {
  if (url == NULL || method == NULL)
    return http_json_response("{\"error\":\"invalid request\"}",
                              MHD_HTTP_BAD_REQUEST);

  if (strcmp(url, "/api/v1/services/health/check") == 0) {
    if (strcmp(method, "POST") != 0)
      return http_json_response("{\"error\":\"method not allowed\"}",
                                MHD_HTTP_METHOD_NOT_ALLOWED);
    return handle_service_checks(body);
  }
  if (strcmp(url, "/api/v1/services") == 0) {
    if (strcmp(method, "GET") != 0)
      return http_json_response("{\"error\":\"method not allowed\"}",
                                MHD_HTTP_METHOD_NOT_ALLOWED);
    return list_services_handler();
  }
  if (strcmp(url, "/api/v1/services/installed") == 0) {
    if (strcmp(method, "GET") != 0)
      return http_json_response("{\"error\":\"method not allowed\"}",
                                MHD_HTTP_METHOD_NOT_ALLOWED);
    return get_all_installed_service_handler();
  }

  const char *prefix = "/api/v1/services/";
  if (!route_matches(url, "/api/v1/services"))
    return http_json_response("{\"error\":\"not found\"}",
                              MHD_HTTP_NOT_FOUND);
  const char *id_text = url + strlen(prefix);
  int service_id = 0;
  if (strncmp(url, prefix, strlen(prefix)) != 0 || strchr(id_text, '/') != NULL ||
      !parse_service_id(id_text, &service_id))
    return http_json_response("{\"error\":\"invalid service id\"}",
                              MHD_HTTP_BAD_REQUEST);

  if (strcmp(method, "GET") == 0)
    return find_service_by_id_handler(service_id);
  if (strcmp(method, "DELETE") == 0)
    return delete_service_handler(service_id, body);
  return http_json_response("{\"error\":\"method not allowed\"}",
                            MHD_HTTP_METHOD_NOT_ALLOWED);
}

HTTP_response setup_router(const char *url, const char *method,
                           const char *body) {
  if (url == NULL || method == NULL)
    return http_json_response("{\"error\":\"invalid request\"}",
                              MHD_HTTP_BAD_REQUEST);
  if (strcmp(url, "/api/v1/setups") != 0)
    return http_json_response("{\"error\":\"not found\"}",
                              MHD_HTTP_NOT_FOUND);
  if (strcmp(method, "POST") != 0)
    return http_json_response("{\"error\":\"method not allowed\"}",
                              MHD_HTTP_METHOD_NOT_ALLOWED);
  return execute_service_handler(body);
}
