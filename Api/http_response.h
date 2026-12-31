#ifndef API_HTTP_RESPONSE_H
#define API_HTTP_RESPONSE_H

#include <stdbool.h>

typedef struct {
  const char *body;
  int status;
  bool body_owned;
} HTTP_response;

HTTP_response http_json_response(const char *body, int status);

#endif
