#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include "toml-c.h"
#define i_import
#include "stc/cstr.h"

typedef struct {
  cstr name;
  cstr url;
} Project;

Project Project_clone(Project project)
{
  project.name = cstr_clone(project.name);
  project.url  = cstr_clone(project.url);
  return project;
}

void Project_drop(Project *self)
{
  cstr_drop(&self->name);
  cstr_drop(&self->url);
}

#define T Projects, Project, (c_class_key)
#include "stc/vec.h"

typedef struct {
  cstr name;
  cstr description;
  Projects projects;
} User;

User User_clone(User user)
{
  user.name        = cstr_clone(user.name);
  user.description = cstr_clone(user.description);
  user.projects    = Projects_clone(user.projects);
  return user;
}

void User_drop(User *self)
{
  cstr_drop(&self->name);
  cstr_drop(&self->description);
  Projects_drop(&self->projects);
}

#define CONFIG_PATH "./data/config.toml"

bool config_path_exists(const char *path) {
  struct stat buf;
  if (stat(path, &buf) == -1) {
    return false;
  }
  return true;
}

cstr config_read_file(const char *path)
{
  cstr config = cstr_from_file(path);
  return config;
}

void config_query_user_projects(toml_table_t *entry, Projects *user_projects)
{
  toml_array_t *projects = toml_table_array(entry, "projects");
  if (!projects) {
    return;
  }

  for (c_range32(i, toml_array_len(projects))) {
    toml_table_t *project = toml_array_table(projects, i);
    toml_value_t name = toml_table_string(project, "name");
    toml_value_t url  = toml_table_string(project, "url");

    if (name.ok && url.ok) {
      Projects_push(
                    user_projects,
                    (Project){cstr_from(name.u.s), cstr_from(url.u.s)}
                   );
    }
    free(name.u.s);
    free(url.u.s);
  }
}

bool config_query_user(cstr *request_user, User *user)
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
  bool found = false;
  for (c_range32(i, toml_array_len(users)))
    {
      toml_table_t *entry = toml_array_table(users, i);
      toml_value_t name = toml_table_string(entry, "name");
      if (!name.ok) {
        return false;
      }
      found = strcmp(name.u.s, cstr_str(request_user)) == 0;
      if (found) {
        user->name = cstr_from(name.u.s);
        toml_value_t description = toml_table_string(entry, "description");
        printf("INFO: found user: %s\n", cstr_str(&user->name));
        config_query_user_projects(entry, &user->projects);
        if (description.ok) {
          user->description = cstr_from(description.u.s);
          free(description.u.s);
          break;
        }
      }
    }
  toml_free(config);
  return found;
}

static void config_escape(const cstr *value, cstr *escaped)
{
  const char *buf = cstr_str(value);
  for (c_range(index, cstr_size(value)))
    {
      char character = buf[index];
      if (character == '"')
        {
          cstr_append(escaped, "\\\"");
        }
      else if (character == '\\')
        {
          cstr_append(escaped, "\\\\");
        }
      else if ((unsigned char)character < 0x20 || character == 0x7f)
        {
          cstr_append_fmt(escaped, "\\u%04x", (unsigned char)character);
        }
      else
        {
          cstr_append_n(escaped, &character, 1);
        }
    }
}

bool config_append_user(const cstr *name, const cstr *description)
{
  cstr entry = cstr_init();
  cstr_append(&entry, "\n[[users]]\nname         = \"");
  cstr_append(&entry, "\"\ndescription = \"");
  config_escape(name, &entry);
  config_escape(description, &entry);
  cstr_append(&entry, "\"\n");

  FILE *file = fopen(CONFIG_PATH, "a");
  if (!file)
    {
      cstr_drop(&entry);
      return false;
    }
  size_t size = (size_t)cstr_size(&entry);
  bool written = fwrite(cstr_str(&entry), 1, size, file) == size;
  if (fclose(file) != 0)
    {
      written = false;
    }
  cstr_drop(&entry);
  return written;
}
