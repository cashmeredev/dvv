#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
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
  Project projects;
} User;

User User_clone(User user)
{
  user.name        = cstr_clone(user.name);
  user.description = cstr_clone(user.description);
  user.projects    = Project_clone(user.projects);
  return user;
}

void User_drop(User *self)
{
  cstr_drop(&self->name);
  cstr_drop(&self->description);
  Project_drop(&self->projects);
}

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

void config_query_user_projects(toml_table_t *entry)
{
  toml_array_t *projects = toml_table_array(entry, "projects");
  if (!projects) {
    return;
  }

  for (c_range32(i, toml_array_len(projects))) {
    toml_table_t *project = toml_array_table(projects, i);
    toml_value_t name = toml_table_string(project, "name");

    if (!name.ok) {
    continue;
    }
    printf("INFO: project: %s\n", name.u.s);
    free(name.u.s);
    }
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
  for (c_range32(i, toml_array_len(users)))
    {
      toml_table_t *entry = toml_array_table(users, i);
      toml_value_t name = toml_table_string(entry, "name");
      if (!name.ok) {
        continue;
      }
      bool found = strcmp(name.u.s, user) == 0;
      free(name.u.s);
      if (found) {
        printf("INFO: found user: %s\n", user);
        config_query_user_projects(entry);
      }
    }
  toml_free(config);
  return true;
}
