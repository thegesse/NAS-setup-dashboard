#ifndef API_ROUTERS_ROUTER_H
#define API_ROUTERS_ROUTER_H

#include "../http_response.h"

HTTP_response api_router(const char *url, const char *method,
                         const char *body);
HTTP_response health_router(const char *url, const char *method);
HTTP_response logs_router(const char *url, const char *method);
HTTP_response service_router(const char *url, const char *method,
                             const char *body);
HTTP_response ssh_check_router(const char *url, const char *method,
                               const char *body);
HTTP_response setup_router(const char *url, const char *method,
                           const char *body);

#endif
