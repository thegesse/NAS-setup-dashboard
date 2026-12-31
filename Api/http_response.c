#include "http_response.h"

#include <stdlib.h>
#include <string.h>

HTTP_response http_json_response(const char *body, int status) {
  if (body == NULL)
    return (HTTP_response){.body = "{\"error\":\"invalid response body\"}",
                           .status = 500};

  size_t body_size = strlen(body) + 1;
  char *copy = malloc(body_size);
  if (copy == NULL)
    return (HTTP_response){.body = "{\"error\":\"out of memory\"}",
                           .status = 500};

  memcpy(copy, body, body_size);
  return (HTTP_response){.body = copy, .status = status, .body_owned = true};
}
