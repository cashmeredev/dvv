#include "sqlite3.h"
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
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

#define DATABASE_PATH "./data/dvv.db"

#define SQL_SCHEMA                                                       \
  "PRAGMA foreign_keys = ON;"                                            \
  "CREATE TABLE IF NOT EXISTS users ("                                   \
  "  id          INTEGER PRIMARY KEY,"                                   \
  "  name        TEXT NOT NULL UNIQUE,"                                  \
  "  description TEXT NOT NULL DEFAULT '',"                              \
  "  public_key  BLOB"                                                   \
  ");"                                                                   \
  "CREATE TABLE IF NOT EXISTS projects ("                                \
  "  id        INTEGER PRIMARY KEY,"                                     \
  "  user_id   INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE," \
  "  name      TEXT NOT NULL,"                                           \
  "  url       TEXT NOT NULL,"                                           \
  "  signature BLOB,"                                                    \
  "  UNIQUE (user_id, url)"                                              \
  ");"

#define SQL_SELECT_USER \
  "SELECT id, name, description FROM users WHERE name = ?1;"

#define SQL_SELECT_PROJECTS \
  "SELECT name, url FROM projects WHERE user_id = ?1 ORDER BY id;"

#define SQL_INSERT_USER \
  "INSERT INTO users (name, description) VALUES (?1, ?2);"

static sqlite3 *db;
static bool db_open(void)
{
  if (sqlite3_open(DATABASE_PATH, &db) != SQLITE_OK)
    {
      printf("ERROR: could not open database: %s\n", sqlite3_errmsg(db));
      return false;
    }
  if (sqlite3_exec(db, SQL_SCHEMA, NULL, NULL, NULL) != SQLITE_OK)
    {
      printf("ERROR: could not create database schema: %s\n", sqlite3_errmsg(db));
      return false;
    }
  return true;
}

bool db_query_user(cstr *name, User *user) {
  sqlite3_stmt *statement;
  sqlite3_prepare_v2(db, SQL_SELECT_USER, -1, &statement, NULL);
  sqlite3_bind_text(statement, 1, cstr_str(name), -1, SQLITE_STATIC);

  if (sqlite3_step(statement) == SQLITE_ROW)
    {
      user -> name        = cstr_from((const char *)sqlite3_column_text(statement, 1));
      user -> description = cstr_from((const char *)sqlite3_column_text(statement, 2));
      sqlite3_finalize(statement);
      return true;
    }

  else {
    sqlite3_finalize(statement);
    return false;
  }
}

bool db_insert_user(User *user, cstr *name, cstr *description)
{
  sqlite3_stmt *statement;

  sqlite3_prepare_v2(db, SQL_INSERT_USER, -1, &statement, NULL);

  sqlite3_bind_text(statement, 1, cstr_str(name), -1, SQLITE_STATIC);
  sqlite3_bind_text(statement, 2, cstr_str(description), -1, SQLITE_STATIC);
  if (sqlite3_step(statement) == SQLITE_DONE)
    {
      sqlite3_finalize(statement);
      user -> name = *name;
      user -> description = *description;
      return true;
    }
  else {
    sqlite3_finalize(statement);
    return false;
  }
}
