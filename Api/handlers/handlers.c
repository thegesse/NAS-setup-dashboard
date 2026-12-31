#ifndef _WIN32
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#else
#define strdup _strdup
#endif

#include <cjson/cJSON.h>
#include <limits.h>
#include <microhttpd.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "../../utils/utils.h"
#include "../services/services.h"
#include "handlers.h"

HTTP_response handle_service_checks(const char *json_payload) {
  if (!json_payload || strlen(json_payload) == 0) {
    return http_json_response("{\"error\":\"missing JSON body\"}", 400);
  }

  cJSON *json = cJSON_Parse(json_payload);
  if (!json) {
    return http_json_response("{\"error\":\"invalid JSON\"}", 400);
  }

  const cJSON *service_name =
      cJSON_GetObjectItemCaseSensitive(json, "service_name");

  const cJSON *service_url = cJSON_GetObjectItemCaseSensitive(json, "url");

  if (!cJSON_IsObject(json) || !cJSON_IsString(service_name) ||
      service_name->valuestring == NULL || !cJSON_IsString(service_url) ||
      service_url->valuestring == NULL ||
      service_name->valuestring[0] == '\0' ||
      service_url->valuestring[0] == '\0') {
    cJSON_Delete(json);
    return http_json_response(
        "{\"error\":\"service_name and url must be non-empty strings\"}", 400);
  }

  const char *url = service_url->valuestring;
  if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"url must use HTTP or HTTPS\"}",
                              400);
  }

  if (!service_exists(service_name->valuestring)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"service not found\"}", 404);
  }

  if (!check_service_already_installed(service_name->valuestring)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"service not found\"}", 404);
  }

  bool healthy = service_is_healthy(url);
  cJSON_Delete(json);

  if (!healthy)
    return http_json_response("{\"status\":\"unhealthy\"}", 503);

  return http_json_response("{\"status\":\"healthy\"}", 200);
}

static bool valid_ssh_target(const char *ssh_target) {
  return ssh_target != NULL && ssh_target[0] != '\0' && ssh_target[0] != '-' &&
         strpbrk(ssh_target, " \t\r\n") == NULL;
}

static bool get_json_service_id(const cJSON *json, int *service_id) {
  const cJSON *id = cJSON_GetObjectItemCaseSensitive(json, "service_id");
  if (!cJSON_IsNumber(id) || id->valuedouble <= 0 ||
      id->valuedouble > INT_MAX ||
      id->valuedouble != (double)(int)id->valuedouble)
    return false;
  *service_id = (int)id->valuedouble;
  return true;
}

HTTP_response execute_service_handler(const char *json_payload) {
  if (json_payload == NULL || json_payload[0] == '\0')
    return http_json_response("{\"error\":\"missing JSON body\"}",
                              MHD_HTTP_BAD_REQUEST);

  cJSON *json = cJSON_Parse(json_payload);
  if (!cJSON_IsObject(json)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"invalid JSON object\"}",
                              MHD_HTTP_BAD_REQUEST);
  }

  int service_id = 0;
  const cJSON *ssh_target_item =
      cJSON_GetObjectItemCaseSensitive(json, "ssh_target");
  const char *ssh_target =
      cJSON_IsString(ssh_target_item) ? ssh_target_item->valuestring : NULL;
  if (!get_json_service_id(json, &service_id) ||
      !valid_ssh_target(ssh_target)) {
    cJSON_Delete(json);
    return http_json_response(
        "{\"error\":\"service_id must be a positive integer and "
        "ssh_target must be a non-empty SSH target\"}",
        MHD_HTTP_BAD_REQUEST);
  }

  if (!service_id_exists(service_id)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"service not found\"}",
                              MHD_HTTP_NOT_FOUND);
  }
  if (!run_install_script(service_id, ssh_target)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"service installation failed\"}",
                              MHD_HTTP_BAD_GATEWAY);
  }
  if (!update_installed_service_state(service_id, ssh_target, true)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"service installed but profile "
                              "state could not be saved\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  }

  cJSON_Delete(json);
  return http_json_response("{\"status\":\"installed\"}", MHD_HTTP_OK);
}

HTTP_response get_all_installed_service_handler(void) {
  cJSON *services = get_all_installed_service();
  char *body = services ? cJSON_PrintUnformatted(services) : NULL;
  cJSON_Delete(services);

  if (body == NULL) {
    return (HTTP_response){
        .body = strdup("{\"error\":\"could not load installed services\"}"),
        .status = MHD_HTTP_INTERNAL_SERVER_ERROR,
        .body_owned = true};
  }
  return (HTTP_response){
      .body = body, .status = MHD_HTTP_OK, .body_owned = true};
}

HTTP_response find_service_by_id_handler(int service_id) {
  if (service_id <= 0 || service_id == DELETE_SCRIPT_ID) {
    return http_json_response(
        "{\"error\":\"the service you requested isn't available\"}",
        MHD_HTTP_BAD_REQUEST);
  }
  cJSON *service = get_service_by_id(service_id);
  if (!cJSON_IsObject(service)) {
    return http_json_response("{\"error\":\"service not found\"}",
                              MHD_HTTP_NOT_FOUND);
  }

  const cJSON *name = cJSON_GetObjectItemCaseSensitive(service, "name");
  if (!cJSON_IsString(name) || name->valuestring == NULL ||
      name->valuestring[0] == '\0') {
    cJSON_Delete(service);
    return http_json_response("{\"error\":\"couldnt load service\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  }
  char *body = cJSON_PrintUnformatted(service);
  cJSON_Delete(service);

  if (body == NULL) {
    return http_json_response("{\"error\":\"couldn't serialize service\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  }
  return (HTTP_response){
      .body = body, .status = MHD_HTTP_OK, .body_owned = true};
}

HTTP_response list_services_handler(void) {
  cJSON *services = get_service();
  if (!cJSON_IsArray(services)) {
    cJSON_Delete(services);
    return http_json_response("{\"error\":\"couldn't load services\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  }
  char *body = cJSON_PrintUnformatted(services);
  cJSON_Delete(services);

  if (body == NULL) {
    return http_json_response("{\"error\":\"couldn't serialize services\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  }
  return (HTTP_response){
      .body = body, .status = MHD_HTTP_OK, .body_owned = true};
}

HTTP_response delete_service_handler(int service_id, const char *json_payload) {
  if (json_payload == NULL || json_payload[0] == '\0')
    return http_json_response("{\"error\":\"missing JSON body\"}",
                              MHD_HTTP_BAD_REQUEST);

  cJSON *json = cJSON_Parse(json_payload);
  if (!cJSON_IsObject(json)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"invalid JSON object\"}",
                              MHD_HTTP_BAD_REQUEST);
  }

  const cJSON *ssh_target_item =
      cJSON_GetObjectItemCaseSensitive(json, "ssh_target");
  const char *ssh_target =
      cJSON_IsString(ssh_target_item) ? ssh_target_item->valuestring : NULL;
  if (!valid_ssh_target(ssh_target)) {
    cJSON_Delete(json);
    return http_json_response(
        "{\"error\":\"ssh_target must be a non-empty SSH target\"}",
        MHD_HTTP_BAD_REQUEST);
  }

  if (!service_id_exists(service_id)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"service not found\"}",
                              MHD_HTTP_NOT_FOUND);
  }
  if (!run_delete_script(service_id, ssh_target)) {
    cJSON_Delete(json);
    return http_json_response(
        "{\"error\":\"service uninstall failed on target\"}",
        MHD_HTTP_BAD_GATEWAY);
  }
  if (!update_installed_service_state(service_id, ssh_target, false)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"service removed but profile "
                              "state could not be saved\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  }

  cJSON_Delete(json);
  return http_json_response("{\"status\":\"removed\"}", MHD_HTTP_OK);
}

HTTP_response add_server_url_handler(const char *json_payload) {
  if (json_payload == NULL || json_payload[0] == '\0')
    return http_json_response("{\"error\":\"could not load json body\"}",
                              MHD_HTTP_BAD_REQUEST);
  cJSON *json = cJSON_Parse(json_payload);
  if (!cJSON_IsObject(json)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"invalid JSON object\"}",
                              MHD_HTTP_BAD_REQUEST);
  }
  const cJSON *server_url =
      cJSON_GetObjectItemCaseSensitive(json, "server_url");
  if (!cJSON_IsString(server_url) || server_url->valuestring == NULL ||
      server_url->valuestring[0] == '\0') {
    cJSON_Delete(json);
    return http_json_response(
        "{\"error\":\"server_url must be a non-empty string\"}",
        MHD_HTTP_BAD_REQUEST);
  }
  if (!add_url_to_profile(server_url->valuestring)) {
    cJSON_Delete(json);
    return http_json_response(
        "{\"error\":\"server url wasnt able to be added\"}",
        MHD_HTTP_INTERNAL_SERVER_ERROR);
  }
  cJSON_Delete(json);
  return http_json_response("{\"status\":\"server_url saved\"}", MHD_HTTP_OK);
}

HTTP_response get_server_url_handler(void) {
  char *server_url = get_url_from_profile();
  if (server_url == NULL)
    return http_json_response("{\"error\":\"could not load server url\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);

  cJSON *json = cJSON_CreateObject();
  if (json == NULL ||
      cJSON_AddStringToObject(json, "server_url", server_url) == NULL) {
    free(server_url);
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"could not create response\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  }
  free(server_url);

  char *body = cJSON_PrintUnformatted(json);
  cJSON_Delete(json);
  if (body == NULL)
    return http_json_response("{\"error\":\"could not serialize response\"}",
                              MHD_HTTP_INTERNAL_SERVER_ERROR);
  return (HTTP_response){
      .body = body, .status = MHD_HTTP_OK, .body_owned = true};
}

HTTP_response ssh_check_handler(const char *json_payload) {
  if (json_payload == NULL || json_payload[0] == '\0')
    return http_json_response("{\"error\":\"could not load json body\"}",
                              MHD_HTTP_BAD_REQUEST);

  cJSON *json = cJSON_Parse(json_payload);
  if (!cJSON_IsObject(json)) {
    cJSON_Delete(json);
    return http_json_response("{\"error\":\"invalid JSON object\"}",
                              MHD_HTTP_BAD_REQUEST);
  }
  const cJSON *server_url =
      cJSON_GetObjectItemCaseSensitive(json, "server_url");
  if (!cJSON_IsString(server_url) || server_url->valuestring == NULL ||
      server_url->valuestring[0] == '\0') {
    cJSON_Delete(json);
    return http_json_response(
        "{\"error\":\"server_url must be a non-empty string\"}",
        MHD_HTTP_BAD_REQUEST);
  }

  ssh_check_status status = ssh_check_service(server_url->valuestring);
  cJSON_Delete(json);

  switch (status) {
  case SSH_CHECK_SUCCESS:
    return http_json_response("{\"status\":\"ok\"}", MHD_HTTP_OK);
  case SSH_CHECK_INVALID_TARGET:
    return http_json_response("{\"error\":\"invalid server url\"}",
                              MHD_HTTP_BAD_REQUEST);
  case SSH_CHECK_FAILED:
    return http_json_response("{\"status\":\"ssh failed\"}",
                              MHD_HTTP_BAD_GATEWAY);
  case SSH_CHECK_TIMEOUT:
    return http_json_response(
        "{\"status\":\"connection took too long, connection interrupted\"}",
        MHD_HTTP_GATEWAY_TIMEOUT);
  case SSH_CHECK_INTERNAL_ERROR:
    return http_json_response(
        "{\"error\":\"internal server error, connection interrupted\"}",
        MHD_HTTP_INTERNAL_SERVER_ERROR);
  }
  return http_json_response("{\"error\":\"unknown status\"}",
                            MHD_HTTP_INTERNAL_SERVER_ERROR);
}
