#ifndef SERVICES_H
#define SERVICES_H

#include <cjson/cJSON.h>
#include <stdbool.h>

#define DELETE_SCRIPT_ID 11
typedef enum { SCRIPT_TYPE_POWERSHELL, SCRIPT_TYPE_BASH } script_type;
typedef enum { SUCCESS, NO_RESPONSE, NOT_FOUND, INVALID } status;

typedef struct {
  int script_id;
  script_type type;
  const char *script_url;
} install_script;

typedef enum {
  SSH_CHECK_SUCCESS,
  SSH_CHECK_INVALID_TARGET,
  SSH_CHECK_FAILED,
  SSH_CHECK_TIMEOUT,
  SSH_CHECK_INTERNAL_ERROR

} ssh_check_status;

void check_already_installed();
bool check_service_already_installed(const char *service_name);
bool service_exists(const char *service_name);
bool service_is_healthy(const char *url);
bool run_install_script(int service_id, const char *ssh_target);
bool run_delete_script(int service_id, const char *ssh_target);
bool service_id_exists(int service_id);
bool update_installed_service_state(int service_id, const char *ssh_target,
                                    bool installed);
cJSON *get_service();
cJSON *get_service_by_id(int service_id);
cJSON *get_all_installed_service(void);
ssh_check_status ssh_check_service(const char *server_url);
bool add_url_to_profile(const char *server_url);
char *get_url_from_profile(void);
#endif
