#include <cjson/cJSON.h>
#include <curl/curl.h>
#include <errno.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <process.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "services.h"
#include "../../utils/utils.h"

static atomic_flag profile_state_lock = ATOMIC_FLAG_INIT;
static cJSON *load_json_file(const char *path);
static cJSON *load_services_catalog(void);
static const cJSON *find_service(const cJSON *catalog, int service_id);

// helpers
// health check script
static size_t discard_body(char *data, size_t size, size_t count, void *ctx) {
  (void)data;
  (void)ctx;
  return size * count;
}

static int run_quiet(char *const argv[]) {
#ifdef _WIN32
  intptr_t result = _spawnvp(_P_WAIT, argv[0], (const char *const *)argv);
  return result < 0 ? -1 : (int)result;
#else
  pid_t pid = fork();
  if (pid < 0)
    return -1;

  if (pid == 0) {
    int null_fd = open("/dev/null", O_RDWR);
    if (null_fd >= 0) {
      dup2(null_fd, STDIN_FILENO);
      dup2(null_fd, STDOUT_FILENO);
      dup2(null_fd, STDERR_FILENO);
    }
    execvp(argv[0], argv);
    _exit(127);
  }
  int status;
  while (waitpid(pid, &status, 0) < 0) {
    if (errno != EINTR)
      return -1;
  }
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

bool service_is_healthy(const char *url) {
  CURL *curl = curl_easy_init();
  if (curl == NULL)
    return false;

  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, discard_body);
  curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, 2000L);
  curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 5000L);

  CURLcode result = curl_easy_perform(curl);
  long status = 0;
  if (result == CURLE_OK)
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

  curl_easy_cleanup(curl);
  return result == CURLE_OK && status >= 200 && status < 300;
}

void check_already_installed() {
  FILE *user_profile = fopen("Ressources/user/profile.json", "r");
  if (user_profile == NULL) {
    printf("Error could not open the file user profile\n");
  }
  // read file contents -> into a string
  char buffer[1024];
  int len = fread(buffer, 1, sizeof(buffer), user_profile);
  fclose(user_profile);

  cJSON *json = cJSON_Parse(buffer);
  if (json == NULL) {
    const char *error_ptr = cJSON_GetErrorPtr();
    if (error_ptr != NULL) {
      printf("Error: %s\n", error_ptr);
    }
    cJSON_Delete(json);
  }

  cJSON *activated =
      cJSON_GetObjectItemCaseSensitive(json, "available_services");
  if (cJSON_IsString(activated) && (activated->valuestring != NULL)) {
    printf("activated: %s\n", activated->valuestring);
  }

  cJSON_Delete(json);
}

bool check_service_already_installed(const char *service_name) {
  if (service_name == NULL || service_name[0] == '\0')
    return false;

  cJSON *profile = load_json_file("Ressources/user/profile.json");
  cJSON *catalog = load_services_catalog();
  if (profile == NULL || catalog == NULL) {
    cJSON_Delete(profile);
    cJSON_Delete(catalog);
    return false;
  }

  const cJSON *users = cJSON_GetObjectItemCaseSensitive(profile, "user");
  const cJSON *user =
      cJSON_IsArray(users) ? cJSON_GetArrayItem(users, 0) : NULL;
  const cJSON *available =
      cJSON_IsObject(user)
          ? cJSON_GetObjectItemCaseSensitive(user, "available_services")
          : NULL;
  bool installed = false;
  if (cJSON_IsObject(available)) {
    const cJSON *target_services = NULL;
    cJSON_ArrayForEach(target_services, available) {
      if (!cJSON_IsArray(target_services))
        continue;
      const cJSON *id_item = NULL;
      cJSON_ArrayForEach(id_item, target_services) {
        if (!cJSON_IsString(id_item) || id_item->valuestring == NULL)
          continue;
        errno = 0;
        char *end = NULL;
        long id = strtol(id_item->valuestring, &end, 10);
        if (errno != 0 || end == id_item->valuestring || *end != '\0' ||
            id <= 0 || id > INT32_MAX)
          continue;

        const cJSON *service = find_service(catalog, (int)id);
        const cJSON *name =
            service != NULL ? cJSON_GetObjectItemCaseSensitive(service, "name")
                            : NULL;
        if (cJSON_IsString(name) && name->valuestring != NULL &&
            strcmp(name->valuestring, service_name) == 0) {
          installed = true;
          break;
        }
      }
      if (installed)
        break;
    }
  }

  cJSON_Delete(profile);
  cJSON_Delete(catalog);
  return installed;
}

cJSON *get_all_installed_service(void) {
  cJSON *profile = load_json_file("Ressources/user/profile.json");
  if (profile == NULL)
    return NULL;

  cJSON *result = cJSON_CreateObject();
  cJSON *targets =
      result != NULL ? cJSON_AddArrayToObject(result, "targets") : NULL;
  if (result == NULL || targets == NULL) {
    cJSON_Delete(result);
    cJSON_Delete(profile);
    return NULL;
  }

  const cJSON *users = cJSON_GetObjectItemCaseSensitive(profile, "user");
  const cJSON *user =
      cJSON_IsArray(users) ? cJSON_GetArrayItem(users, 0) : NULL;
  const cJSON *available =
      cJSON_IsObject(user)
          ? cJSON_GetObjectItemCaseSensitive(user, "available_services")
          : NULL;

  const cJSON *entry = NULL;
  if (cJSON_IsObject(available)) {
    cJSON_ArrayForEach(entry, available) {
      const char *key = entry->string;
      if (key == NULL || strncmp(key, "nas:", 4) != 0 || key[4] == '\0' ||
          !cJSON_IsArray(entry))
        continue;

      cJSON *target = cJSON_CreateObject();
      cJSON *service_ids = cJSON_Duplicate(entry, true);
      if (target == NULL || service_ids == NULL) {
        cJSON_Delete(service_ids);
        cJSON_Delete(target);
        cJSON_Delete(result);
        cJSON_Delete(profile);
        return NULL;
      }

      if (cJSON_AddStringToObject(target, "type", "nas") == NULL ||
          cJSON_AddStringToObject(target, "ssh_target", key + 4) == NULL ||
          !cJSON_AddItemToObject(target, "service_ids", service_ids)) {
        cJSON_Delete(service_ids);
        cJSON_Delete(target);
        cJSON_Delete(result);
        cJSON_Delete(profile);
        return NULL;
      }
      if (!cJSON_AddItemToArray(targets, target)) {
        cJSON_Delete(target);
        cJSON_Delete(result);
        cJSON_Delete(profile);
        return NULL;
      }
    }
  }

  cJSON_Delete(profile);
  return result;
}

bool service_exists(const char *service_name) {
  if (service_name == NULL || service_name[0] == '\0')
    return false;

  FILE *file = fopen("Ressources/memory/services.json", "rb");
  if (file == NULL)
    return false;

  if (fseek(file, 0, SEEK_END) != 0) {
    fclose(file);
    return false;
  }

  long file_size = ftell(file);
  if (file_size < 0 || fseek(file, 0, SEEK_SET) != 0) {
    fclose(file);
    return false;
  }

  char *json_text = malloc((size_t)file_size + 1);
  if (json_text == NULL) {
    fclose(file);
    return false;
  }

  size_t bytes_read = fread(json_text, 1, (size_t)file_size, file);
  fclose(file);
  if (bytes_read != (size_t)file_size) {
    free(json_text);
    return false;
  }
  json_text[file_size] = '\0';

  cJSON *root = cJSON_Parse(json_text);
  free(json_text);
  if (root == NULL)
    return false;

  bool found = false;
  const cJSON *services = cJSON_GetObjectItemCaseSensitive(root, "services");
  if (cJSON_IsArray(services)) {
    const cJSON *service = NULL;
    cJSON_ArrayForEach(service, services) {
      const cJSON *name = cJSON_GetObjectItemCaseSensitive(service, "name");
      if (cJSON_IsString(name) && name->valuestring != NULL &&
          strcmp(name->valuestring, service_name) == 0) {
        found = true;
        break;
      }
    }
  }

  cJSON_Delete(root);
  return found;
}

static cJSON *load_json_file(const char *path) {
  FILE *file = fopen(path, "rb");
  if (file == NULL)
    return NULL;

  if (fseek(file, 0, SEEK_END) != 0) {
    fclose(file);
    return NULL;
  }
  long file_size = ftell(file);
  if (file_size < 0 || fseek(file, 0, SEEK_SET) != 0) {
    fclose(file);
    return NULL;
  }

  char *text = malloc((size_t)file_size + 1);
  if (text == NULL) {
    fclose(file);
    return NULL;
  }

  size_t bytes_read = fread(text, 1, (size_t)file_size, file);
  fclose(file);
  if (bytes_read != (size_t)file_size) {
    free(text);
    return NULL;
  }
  text[file_size] = '\0';

  cJSON *catalog = cJSON_Parse(text);
  free(text);
  return catalog;
}

static cJSON *load_services_catalog(void) {
  return load_json_file("Ressources/memory/services.json");
}

static const cJSON *find_service(const cJSON *catalog, int service_id) {
  char id_text[16];

  int id_length = snprintf(id_text, sizeof(id_text), "%d", service_id);
  if (id_length < 0 || (size_t)id_length >= sizeof(id_text))
    return NULL;

  const cJSON *service_list =
      cJSON_GetObjectItemCaseSensitive(catalog, "services");
  if (cJSON_IsArray(service_list)) {
    const cJSON *service = NULL;
    cJSON_ArrayForEach(service, service_list) {
      const cJSON *id = cJSON_GetObjectItemCaseSensitive(service, "id");
      if (cJSON_IsString(id) && id->valuestring != NULL &&
          strcmp(id->valuestring, id_text) == 0) {
        return service;
      }
    }
  }
  return NULL;
}

bool add_url_to_profile(const char *server_url) {
  if (server_url == NULL || server_url[0] == '\0')
    return false;

  FILE *file = fopen("Ressources/user/profile.json", "rb");
  if (file == NULL)
    return false;

  if (fseek(file, 0, SEEK_END) != 0) {
    fclose(file);
    return false;
  }
  long file_size = ftell(file);
  if (file_size < 0 || fseek(file, 0, SEEK_SET) != 0) {
    fclose(file);
    return false;
  }
  char *json_text = malloc((size_t)file_size + 1);
  if (json_text == NULL) {
    fclose(file);
    return false;
  }
  size_t bytes_read = fread(json_text, 1, (size_t)file_size, file);
  fclose(file);

  if (bytes_read != (size_t)file_size) {
    free(json_text);
    return false;
  }
  json_text[file_size] = '\0';

  cJSON *root = cJSON_Parse(json_text);
  free(json_text);
  if (root == NULL)
    return false;

  cJSON *users = cJSON_GetObjectItemCaseSensitive(root, "user");
  if (!cJSON_IsArray(users)) {
    cJSON_Delete(root);
    return false;
  }
  cJSON *user = cJSON_GetArrayItem(users, 0);
  cJSON *url = cJSON_CreateString(server_url);

  if (!cJSON_IsObject(user) || url == NULL ||
      !cJSON_ReplaceItemInObjectCaseSensitive(user, "server_url", url)) {
    cJSON_Delete(url);
    cJSON_Delete(root);
    return false;
  }

  char *text = cJSON_Print(root);
  cJSON_Delete(root);
  if (text == NULL)
    return false;

  FILE *tmp_file = fopen("Ressources/user/profile.json.tmp", "w");
  if (tmp_file == NULL) {
    free(text);
    return false;
  }

  bool ok = fputs(text, tmp_file) != EOF;
  ok = (fclose(tmp_file) == 0) && ok;
  free(text);

  if (ok) {
#ifdef _WIN32
    ok = MoveFileExA("Ressources/user/profile.json.tmp",
                     "Ressources/user/profile.json",
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    ok = rename("Ressources/user/profile.json.tmp",
                "Ressources/user/profile.json") == 0;
#endif
  }
  if (!ok)
    remove("Ressources/user/profile.json.tmp");
  return ok;
}

char *get_url_from_profile(void) {
  cJSON *profile = load_json_file("Ressources/user/profile.json");
  if (profile == NULL)
    return NULL;

  const cJSON *users = cJSON_GetObjectItemCaseSensitive(profile, "user");
  const cJSON *user =
      cJSON_IsArray(users) ? cJSON_GetArrayItem(users, 0) : NULL;
  const cJSON *server_url =
      cJSON_IsObject(user)
          ? cJSON_GetObjectItemCaseSensitive(user, "server_url")
          : NULL;
  if (!cJSON_IsString(server_url) || server_url->valuestring == NULL) {
    cJSON_Delete(profile);
    return NULL;
  }

  size_t length = strlen(server_url->valuestring) + 1;
  char *copy = malloc(length);
  if (copy != NULL)
    memcpy(copy, server_url->valuestring, length);
  cJSON_Delete(profile);
  return copy;
}

cJSON *get_service_by_id(int service_id) {
  cJSON *catalog = load_services_catalog();
  if (catalog == NULL)
    return NULL;

  const cJSON *found = find_service(catalog, service_id);
  cJSON *copy = found != NULL ? cJSON_Duplicate(found, true) : NULL;

  cJSON_Delete(catalog);
  return copy;
}

cJSON *get_service() {
  cJSON *catalog = load_services_catalog();
  if (catalog == NULL) {
    return NULL;
  }

  cJSON *services = cJSON_GetObjectItemCaseSensitive(catalog, "services");

  cJSON *copy =
      cJSON_IsArray(services) ? cJSON_Duplicate(services, true) : NULL;

  cJSON_Delete(catalog);
  if (!cJSON_IsArray(copy)) {
    cJSON_Delete(copy);
    return NULL;
  }

  for (int index = cJSON_GetArraySize(copy) - 1; index >= 0; index--) {
    const cJSON *service = cJSON_GetArrayItem(copy, index);
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(service, "id");
    if (cJSON_IsString(id) && id->valuestring != NULL &&
        strcmp(id->valuestring, "11") == 0)
      cJSON_DeleteItemFromArray(copy, index);
  }
  return copy;
}

ssh_check_status ssh_check_service(const char *server_url) {
  if (server_url == NULL)
    return SSH_CHECK_INVALID_TARGET;

  const char *start =
      strstr(server_url, "://"); // removes http and port from server url;
  start = start ? start + 3 : server_url;
  size_t len = strcspn(start, ":/");

  char target[256];
  if (len == 0 || len >= sizeof(target))
    return SSH_CHECK_INVALID_TARGET;
  memcpy(target, start, len);
  target[len] = '\0';

  char *at = strrchr(target, '@');
  char *host = at ? at + 1 : target;
  if (target[0] == '-' || host[0] == '-' || host[0] == '\0' ||
      strpbrk(target, " \t\r\n") != NULL)
    return SSH_CHECK_INVALID_TARGET;

  char *ssh_args[] = {
      "ssh",  "-o", "BatchMode=yes", "-o", "ConnectTimeout=5", target,
      "true", NULL};
  if (run_quiet(ssh_args) == 0)
    return SSH_CHECK_SUCCESS;

#ifdef _WIN32
  char *ping_args[] = {"ping", "-n", "1", "-w", "2000", host, NULL};
#else
  char *ping_args[] = {"ping", "-c", "1", "-w", "2", host, NULL};
#endif
  return run_quiet(ping_args) == 0 ? SSH_CHECK_FAILED : SSH_CHECK_TIMEOUT;
}

bool service_id_exists(const int service_id) {
  if (service_id <= 0 || service_id == DELETE_SCRIPT_ID)
    return false;
  cJSON *catalog = load_services_catalog();
  if (catalog == NULL)
    return false;
  bool found = find_service(catalog, service_id) != NULL;
  cJSON_Delete(catalog);
  return found;
}

static bool save_profile_json(const cJSON *profile) {
  const char *profile_path = "Ressources/user/profile.json";
  const char *temporary_path = "Ressources/user/profile.json.tmp";
  char *serialized = cJSON_Print(profile);
  if (serialized == NULL)
    return false;

  FILE *file = fopen(temporary_path, "wb");
  if (file == NULL) {
    free(serialized);
    return false;
  }

  size_t size = strlen(serialized);
  bool wrote_all = fwrite(serialized, 1, size, file) == size;
  bool flushed = fflush(file) == 0;
  bool closed = fclose(file) == 0;
  free(serialized);
  if (!wrote_all || !flushed || !closed) {
    remove(temporary_path);
    return false;
  }

#ifdef _WIN32
  if (!MoveFileExA(temporary_path, profile_path,
                   MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
    remove(temporary_path);
    return false;
  }
#else
  if (rename(temporary_path, profile_path) != 0) {
    remove(temporary_path);
    return false;
  }
#endif
  return true;
}

bool update_installed_service_state(const int service_id,
                                    const char *ssh_target,
                                    const bool installed) {
  if (!service_id_exists(service_id) || ssh_target == NULL ||
      ssh_target[0] == '\0' || strpbrk(ssh_target, "\r\n") != NULL)
    return false;

  while (atomic_flag_test_and_set_explicit(&profile_state_lock,
                                           memory_order_acquire)) {
  }

  cJSON *profile = load_json_file("Ressources/user/profile.json");
  if (profile == NULL || !cJSON_IsObject(profile)) {
    cJSON_Delete(profile);
    atomic_flag_clear_explicit(&profile_state_lock, memory_order_release);
    return false;
  }

  cJSON *users = cJSON_GetObjectItemCaseSensitive(profile, "user");
  cJSON *user = cJSON_IsArray(users) ? cJSON_GetArrayItem(users, 0) : NULL;
  cJSON *available =
      cJSON_IsObject(user)
          ? cJSON_GetObjectItemCaseSensitive(user, "available_services")
          : NULL;
  if (!cJSON_IsObject(available)) {
    cJSON_Delete(profile);
    atomic_flag_clear_explicit(&profile_state_lock, memory_order_release);
    return false;
  }

  size_t target_key_size = strlen(ssh_target) + sizeof("nas:");
  char *target_key = malloc(target_key_size);
  if (target_key == NULL) {
    cJSON_Delete(profile);
    atomic_flag_clear_explicit(&profile_state_lock, memory_order_release);
    return false;
  }
  snprintf(target_key, target_key_size, "nas:%s", ssh_target);

  cJSON *services = cJSON_GetObjectItemCaseSensitive(available, target_key);
  if (services == NULL && installed) {
    services = cJSON_CreateArray();
    if (services == NULL ||
        !cJSON_AddItemToObject(available, target_key, services)) {
      cJSON_Delete(services);
      free(target_key);
      cJSON_Delete(profile);
      atomic_flag_clear_explicit(&profile_state_lock, memory_order_release);
      return false;
    }
  }

  bool valid_services = services == NULL || cJSON_IsArray(services);
  char id_text[16];
  snprintf(id_text, sizeof(id_text), "%d", service_id);
  bool found = false;
  if (cJSON_IsArray(services)) {
    int item_count = cJSON_GetArraySize(services);
    for (int index = item_count - 1; index >= 0; index--) {
      cJSON *item = cJSON_GetArrayItem(services, index);
      if (cJSON_IsString(item) && item->valuestring != NULL &&
          strcmp(item->valuestring, id_text) == 0) {
        found = true;
        if (!installed)
          cJSON_DeleteItemFromArray(services, index);
      }
    }
    if (installed && !found) {
      cJSON *id_item = cJSON_CreateString(id_text);
      if (id_item == NULL || !cJSON_AddItemToArray(services, id_item)) {
        cJSON_Delete(id_item);
        valid_services = false;
      }
    }
    if (!installed && cJSON_GetArraySize(services) == 0)
      cJSON_DeleteItemFromObjectCaseSensitive(available, target_key);
  }

  bool saved = valid_services && save_profile_json(profile);
  free(target_key);
  cJSON_Delete(profile);
  atomic_flag_clear_explicit(&profile_state_lock, memory_order_release);
  return saved;
}

static const cJSON *find_service_script(const cJSON *catalog, int service_id) {
  const cJSON *selected_service = find_service(catalog, service_id);

  const cJSON *scripts =
      selected_service != NULL
          ? cJSON_GetObjectItemCaseSensitive(selected_service, "scripts")
          : NULL;
  if (cJSON_IsArray(scripts)) {
    const cJSON *script = NULL;
    cJSON_ArrayForEach(script, scripts) {
      const cJSON *type = cJSON_GetObjectItemCaseSensitive(script, "type");
      const cJSON *path = cJSON_GetObjectItemCaseSensitive(script, "path");
      if (cJSON_IsString(type) && type->valuestring != NULL &&
          cJSON_IsString(path) && path->valuestring != NULL &&
          path->valuestring[0] != '\0' &&
          (strcmp(type->valuestring, "bash") == 0 ||
           strcmp(type->valuestring, "powershell") == 0))
        return script;
    }
  }
  return NULL;
}

static void capture_output_bytes(const char *data, size_t size, char *line,
                                 size_t *line_size) {
  for (size_t index = 0; index < size; index++) {
    char character = data[index];
    if (character == '\r')
      continue;
    if (character == '\n') {
      line[*line_size] = '\0';
      log_backend_line(line);
      *line_size = 0;
      continue;
    }
    line[(*line_size)++] = character;
    if (*line_size == 511) {
      line[*line_size] = '\0';
      log_backend_line(line);
      *line_size = 0;
    }
  }
}

#ifdef _WIN32
static bool append_command_char(char *command, size_t capacity,
                                size_t *position, char character) {
  if (*position + 1 >= capacity)
    return false;
  command[(*position)++] = character;
  command[*position] = '\0';
  return true;
}

static bool append_command_slashes(char *command, size_t capacity,
                                   size_t *position, size_t count) {
  if (count >= capacity || *position >= capacity - count)
    return false;
  for (size_t index = 0; index < count; index++)
    command[(*position)++] = '\\';
  command[*position] = '\0';
  return true;
}

static bool append_windows_argument(char *command, size_t capacity,
                                    size_t *position, const char *argument) {
  if (!append_command_char(command, capacity, position, '"'))
    return false;

  size_t backslashes = 0;
  for (const char *cursor = argument; *cursor != '\0'; cursor++) {
    if (*cursor == '\\') {
      backslashes++;
      continue;
    }
    if (*cursor == '"') {
      if (backslashes > (capacity - *position) / 2 ||
          !append_command_slashes(command, capacity, position,
                                  backslashes * 2 + 1) ||
          !append_command_char(command, capacity, position, '"'))
        return false;
    } else if (!append_command_slashes(command, capacity, position,
                                       backslashes) ||
               !append_command_char(command, capacity, position, *cursor)) {
      return false;
    }
    backslashes = 0;
  }

  if (backslashes > (capacity - *position) / 2 ||
      !append_command_slashes(command, capacity, position, backslashes * 2) ||
      !append_command_char(command, capacity, position, '"') ||
      !append_command_char(command, capacity, position, ' '))
    return false;
  return true;
}

static bool run_windows_script(const char *type, const char *path,
                               const char *arg1, const char *arg2) {
  char command[32768] = "";
  size_t position = 0;
  if (strcmp(type, "bash") == 0) {
    if (!append_windows_argument(command, sizeof(command), &position, "bash"))
      return false;
  } else if (strcmp(type, "powershell") == 0) {
    if (!append_windows_argument(command, sizeof(command), &position,
                                 "powershell.exe") ||
        !append_windows_argument(command, sizeof(command), &position,
                                 "-NoProfile") ||
        !append_windows_argument(command, sizeof(command), &position, "-File"))
      return false;
  } else {
    return false;
  }
  if (!append_windows_argument(command, sizeof(command), &position, path) ||
      !append_windows_argument(command, sizeof(command), &position, arg1) ||
      (arg2 != NULL &&
       !append_windows_argument(command, sizeof(command), &position, arg2)))
    return false;

  SECURITY_ATTRIBUTES security = {sizeof(security), NULL, TRUE};
  HANDLE read_pipe = NULL;
  HANDLE write_pipe = NULL;
  if (!CreatePipe(&read_pipe, &write_pipe, &security, 0) ||
      !SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0)) {
    if (read_pipe != NULL)
      CloseHandle(read_pipe);
    if (write_pipe != NULL)
      CloseHandle(write_pipe);
    return false;
  }

  STARTUPINFOA startup = {0};
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  startup.hStdOutput = write_pipe;
  startup.hStdError = write_pipe;
  PROCESS_INFORMATION process = {0};
  BOOL started = CreateProcessA(NULL, command, NULL, NULL, TRUE,
                                CREATE_NO_WINDOW, NULL, NULL, &startup,
                                &process);
  CloseHandle(write_pipe);
  if (!started) {
    CloseHandle(read_pipe);
    return false;
  }

  char line[512];
  size_t line_size = 0;
  char output[2048];
  DWORD bytes_read = 0;
  while (ReadFile(read_pipe, output, sizeof(output), &bytes_read, NULL) &&
         bytes_read > 0)
    capture_output_bytes(output, bytes_read, line, &line_size);
  CloseHandle(read_pipe);
  if (line_size > 0) {
    line[line_size] = '\0';
    log_backend_line(line);
  }

  WaitForSingleObject(process.hProcess, INFINITE);
  DWORD exit_code = 1;
  GetExitCodeProcess(process.hProcess, &exit_code);
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return exit_code == 0;
}
#endif

static bool execute_service_script(const char *type, const char *path,
                                   const char *arg1, const char *arg2) {
  if (type == NULL || path == NULL || path[0] == '\0' || arg1 == NULL)
    return false;
  log_backend_line("[runner] starting service script");
#ifdef _WIN32
  bool succeeded = run_windows_script(type, path, arg1, arg2);
  log_backend_line(succeeded ? "[runner] service script succeeded"
                            : "[runner] service script failed");
  return succeeded;
#else
  const char *interpreter = NULL;
  const char *interpreter_arg = NULL;
  if (strcmp(type, "bash") == 0) {
    interpreter = "bash";
  } else if (strcmp(type, "powershell") == 0) {
    interpreter = "pwsh";
    interpreter_arg = "-File";
  }

  if (interpreter == NULL)
    return false;

  int output_pipe[2];
  if (pipe(output_pipe) != 0) {
    log_backend_line("[runner] could not create script output pipe");
    return false;
  }

  pid_t child = fork();
  if (child == 0) {
    close(output_pipe[0]);
    if (dup2(output_pipe[1], STDOUT_FILENO) < 0 ||
        dup2(output_pipe[1], STDERR_FILENO) < 0)
      _exit(126);
    close(output_pipe[1]);
    if (interpreter_arg != NULL) {
      if (arg2 != NULL)
        execlp(interpreter, interpreter, interpreter_arg, path, arg1, arg2,
               (char *)NULL);
      else
        execlp(interpreter, interpreter, interpreter_arg, path, arg1,
               (char *)NULL);
    } else if (arg2 != NULL) {
      execlp(interpreter, interpreter, path, arg1, arg2, (char *)NULL);
    } else {
      execlp(interpreter, interpreter, path, arg1, (char *)NULL);
    }
    _exit(127);
  }
  close(output_pipe[1]);
  if (child < 0) {
    close(output_pipe[0]);
    log_backend_line("[runner] could not start service script");
    return false;
  }

  char line[512];
  size_t line_size = 0;
  char output[2048];
  ssize_t bytes_read;
  while ((bytes_read = read(output_pipe[0], output, sizeof(output))) > 0)
    capture_output_bytes(output, (size_t)bytes_read, line, &line_size);
  close(output_pipe[0]);
  if (line_size > 0) {
    line[line_size] = '\0';
    log_backend_line(line);
  }

  int child_status = 0;
  pid_t waited;
  do {
    waited = waitpid(child, &child_status, 0);
  } while (waited < 0 && errno == EINTR);
  bool succeeded = waited == child && WIFEXITED(child_status) &&
                   WEXITSTATUS(child_status) == 0;
  log_backend_line(succeeded ? "[runner] service script succeeded"
                             : "[runner] service script failed");
  return succeeded;
#endif
}

bool run_install_script(const int service_id, const char *ssh_target) {
  if (service_id <= 0 || service_id == DELETE_SCRIPT_ID || ssh_target == NULL ||
      ssh_target[0] == '\0' || ssh_target[0] == '-' ||
      strpbrk(ssh_target, " \t\r\n") != NULL)
    return false;

  cJSON *catalog = load_services_catalog();
  if (catalog == NULL)
    return false;

  const cJSON *script = find_service_script(catalog, service_id);
  const cJSON *type =
      script != NULL ? cJSON_GetObjectItemCaseSensitive(script, "type") : NULL;
  const cJSON *path =
      script != NULL ? cJSON_GetObjectItemCaseSensitive(script, "path") : NULL;

  char log_line[96];
  snprintf(log_line, sizeof(log_line), "[install] service id %d", service_id);
  log_backend_line(log_line);
  bool succeeded = cJSON_IsString(type) && type->valuestring != NULL &&
                   cJSON_IsString(path) && path->valuestring != NULL &&
                   execute_service_script(type->valuestring, path->valuestring,
                                          ssh_target, NULL);
  cJSON_Delete(catalog);
  return succeeded;
}

bool run_delete_script(const int service_id, const char *ssh_target) {
  if (service_id <= 0 || service_id == DELETE_SCRIPT_ID || ssh_target == NULL ||
      ssh_target[0] == '\0' || ssh_target[0] == '-' ||
      strpbrk(ssh_target, " \t\r\n") != NULL)
    return false;

  cJSON *catalog = load_services_catalog();
  if (catalog == NULL)
    return false;

  const cJSON *service = find_service(catalog, service_id);
  const cJSON *service_name_item =
      service != NULL ? cJSON_GetObjectItemCaseSensitive(service, "name")
                      : NULL;
  const char *service_name =
      cJSON_IsString(service_name_item) ? service_name_item->valuestring : NULL;

  bool safe_service_name = service_name != NULL && service_name[0] != '\0' &&
                           strcmp(service_name, "all") != 0;
  for (const char *cursor = service_name; safe_service_name && *cursor;
       cursor++) {
    if (!(('a' <= *cursor && *cursor <= 'z') ||
          ('A' <= *cursor && *cursor <= 'Z') ||
          ('0' <= *cursor && *cursor <= '9') || *cursor == '_' ||
          *cursor == '-'))
      safe_service_name = false;
  }

  const cJSON *delete_script = find_service_script(catalog, DELETE_SCRIPT_ID);
  const cJSON *type =
      delete_script != NULL
          ? cJSON_GetObjectItemCaseSensitive(delete_script, "type")
          : NULL;
  const cJSON *path =
      delete_script != NULL
          ? cJSON_GetObjectItemCaseSensitive(delete_script, "path")
          : NULL;

  char log_line[96];
  snprintf(log_line, sizeof(log_line), "[uninstall] service %s",
           safe_service_name ? service_name : "unknown");
  log_backend_line(log_line);
  bool succeeded = safe_service_name && cJSON_IsString(type) &&
                   type->valuestring != NULL &&
                   strcmp(type->valuestring, "bash") == 0 &&
                   cJSON_IsString(path) && path->valuestring != NULL &&
                   execute_service_script(type->valuestring, path->valuestring,
                                          ssh_target, service_name);
  cJSON_Delete(catalog);
  return succeeded;
}
