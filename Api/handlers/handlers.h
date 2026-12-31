#ifndef BACKEND_HANDLERS_H
#define BACKEND_HANDLERS_H
#include "../http_response.h"

HTTP_response handle_service_checks(const char *json_payload);
HTTP_response execute_service_handler(const char *json_payload);
HTTP_response get_all_installed_service_handler(void);
HTTP_response find_service_by_id_handler(int service_id);
HTTP_response list_services_handler(void);
HTTP_response delete_service_handler(int service_id,
                                     const char *json_payload);
HTTP_response add_server_url_handler(const char *json_payload);
HTTP_response get_server_url_handler(void);
HTTP_response ssh_check_handler(const char *json_payload);

#endif
