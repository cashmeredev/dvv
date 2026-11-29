#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdlib.h>
#include "toml-c.h"

#define CONFIG_PATH "./data/config.toml"

bool config_path_exists(const char *path) {
    struct stat buf;
    if (stat(path, &buf) == -1) {
      return false;
    }
    else {
      return true;
    }
}

cstr config_read_file(const char *path)
{
  cstr config = cstr_from_file(path);
  return config;
}


bool config_query_user(const char *user)
{
  bool toml_file_exists = config_path_exists(CONFIG_PATH);
  if (toml_file_exists == false) {
    printf("ERROR: conf file does not exist. please create one.\n");
    fflush(stdout);
    return true;
  }
  cstr cstr_config = config_read_file(CONFIG_PATH);
  char* cstr_conf = cstr_data(&cstr_config);
  char errbuf[200];
  toml_table_t *config = toml_parse(cstr_conf, errbuf, sizeof(errbuf));
  cstr_drop(&cstr_config);
  if (!config) {
    return false;
  }

  toml_array_t* users = toml_table_array(config, "users");
  if (!users) {
    return false;
  }
  for (int i = 0; i < toml_array_len(users); i++)
    {
      toml_table_t *entry = toml_array_table(users, i);
      toml_value_t name = toml_table_string(entry, "name");
      if (!name.ok) {
        continue;
      }
      bool found = strcmp(name.u.s, user);
      if (found) {
        printf("INFO: found user: %s\n", user);
      }
    }
  toml_free(config);
  return true;
}
