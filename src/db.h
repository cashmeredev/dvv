#include "sqlite3.h"
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#define i_import
#include "stc/cstr.h"
#include <sys/random.h>

static bool generate_keys(uint8_t secret_key[64], uint8_t public_key[32])
{
  uint8_t seed[32];

  if (getrandom(seed, sizeof(seed), 0) != (ssize_t)sizeof(seed))
    {
      return false;
    }
  crypto_ed25519_key_pair(secret_key, public_key, seed);
  return true;
}

typedef struct {
  cstr name;
  cstr url;
  cstr signature;
} Project;

Project Project_clone(Project project)
{
  project.name = cstr_clone(project.name);
  project.url  = cstr_clone(project.url);
  project.signature  = cstr_clone(project.signature);
  return project;
}

void Project_drop(Project *self)
{
  cstr_drop(&self->name);
  cstr_drop(&self->url);
  cstr_drop(&self->signature);
}

#define T Projects, Project, (c_class_key)
#include "stc/vec.h"

typedef struct {
  cstr name;
  cstr description;
  cstr public_key;
  Projects projects;
} User;

User User_clone(User user)
{
  user.name        = cstr_clone(user.name);
  user.description = cstr_clone(user.description);
  user.public_key = cstr_clone(user.public_key);
  user.projects    = Projects_clone(user.projects);
  return user;
}

void User_drop(User *self)
{
  cstr_drop(&self->name);
  cstr_drop(&self->description);
  cstr_drop(&self->public_key);
  Projects_drop(&self->projects);
}

#define T Users, cstr
#include "stc/vec.h"

// TODO: mkdir if not exist
#define DATABASE_PATH "dvv.db"

#define SQL_SCHEMA                                                       \
  "PRAGMA foreign_keys = ON;"                                            \
  "CREATE TABLE IF NOT EXISTS users ("                                   \
  "  id          INTEGER PRIMARY KEY,"                                   \
  "  name        TEXT NOT NULL UNIQUE,"                                  \
  "  description TEXT NOT NULL DEFAULT '',"                              \
  "  public_key  TEXT NOT NULL UNIQUE"                                   \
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
  "SELECT id, name, description, public_key FROM users WHERE name = ?1;"

#define SQL_SELECT_PROJECTS \
  "SELECT name, url, IFNULL(signature, '') FROM projects WHERE user_id = ?1 ORDER BY id;"

#define SQL_INSERT_USER \
  "INSERT INTO users (name, description, public_key) VALUES (?1, ?2, ?3);"

#define SQL_INSERT_PROJECT                                    \
  "INSERT INTO projects (user_id, name, url, signature) "     \
  "SELECT id, ?2, ?3, ?4 FROM users WHERE name = ?1;"

#define SQL_DELETE_PROJECT                                    \
  "DELETE FROM projects WHERE url = ?2 AND user_id = (SELECT id FROM users WHERE name = ?1);"

#define SQL_SELECT_USERS                                      \
  "SELECT name from users;"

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
      user -> public_key  = cstr_from((const char *)sqlite3_column_text(statement, 3));
      sqlite3_int64 user_id = sqlite3_column_int64(statement, 0);
      sqlite3_finalize(statement);
      sqlite3_prepare_v2(db, SQL_SELECT_PROJECTS, -1, &statement, NULL);
      sqlite3_bind_int64(statement, 1, user_id);
      while (sqlite3_step(statement) == SQLITE_ROW)
        {
          Project project = {
            .name      = cstr_from((const char *)sqlite3_column_text(statement, 0)),
            .url       = cstr_from((const char *)sqlite3_column_text(statement, 1)),
            .signature = cstr_from((const char *)sqlite3_column_text(statement, 2)),
          };
          Projects_push(&user->projects, project);
        }
      sqlite3_finalize(statement);
      return true;
    }

  else {
    sqlite3_finalize(statement);
    return false;
  }
}

bool db_insert_user(User *user, cstr *name, cstr *description, cstr *sk)
{
  sqlite3_stmt *statement;
  // TODO: return secret key to user
  uint8_t secret_key[64];
  uint8_t public_key[32];
  if (!generate_keys(secret_key, public_key)) {
    fprintf(stderr, "ERROR: could not generate private and public keys");
    return false;
  }
  cstr hex = cstr_init();
  for (c_range(i, c_countof(public_key))) {
    cstr_append_fmt(&hex, "%02x", public_key[i]);
  }
  for (c_range(i, c_countof(secret_key))) {
    cstr_append_fmt(sk, "%02x", secret_key[i]);
  }

  sqlite3_prepare_v2(db, SQL_INSERT_USER, -1, &statement, NULL);
  sqlite3_bind_text(statement, 1, cstr_str(name), -1, SQLITE_STATIC);
  sqlite3_bind_text(statement, 2, cstr_str(description), -1, SQLITE_STATIC);
  sqlite3_bind_blob(statement, 3, cstr_str(&hex), -1, SQLITE_STATIC);
  if (sqlite3_step(statement) == SQLITE_DONE)
    {
      sqlite3_finalize(statement);
      user -> name        = *name;
      user -> description = *description;
      user -> public_key  = hex;
      return true;
    }
  else {
    sqlite3_finalize(statement);
    return false;
  }
}

bool db_insert_project(cstr *username, cstr *name, cstr *url, cstr *signature)
{
  sqlite3_stmt *statement;
  sqlite3_prepare_v2(db, SQL_INSERT_PROJECT, -1, &statement, NULL);

  sqlite3_bind_text(statement, 1, cstr_str(username),  -1, SQLITE_STATIC);
  sqlite3_bind_text(statement, 2, cstr_str(name),      -1, SQLITE_STATIC);
  sqlite3_bind_text(statement, 3, cstr_str(url),       -1, SQLITE_STATIC);
  sqlite3_bind_text(statement, 4, cstr_str(signature), -1, SQLITE_STATIC);
  if (sqlite3_step(statement) == SQLITE_DONE) {
    sqlite3_finalize(statement);
    return true;
  }
  else {
    sqlite3_finalize(statement);
    return false;
  }
}

bool db_delete_project(cstr *username, cstr *url)
{
  sqlite3_stmt *statement;
  sqlite3_prepare_v2(db, SQL_DELETE_PROJECT, -1, &statement, NULL);

  sqlite3_bind_text(statement, 1, cstr_str(username), -1, SQLITE_STATIC);
  sqlite3_bind_text(statement, 2, cstr_str(url), -1, SQLITE_STATIC);
  if (sqlite3_step(statement) == SQLITE_DONE && sqlite3_changes(db) == 1) {
    sqlite3_finalize(statement);
    return true;
  }
  else {
    sqlite3_finalize(statement);
    return false;
  }
}

bool db_query_users(Users *users)
{
  sqlite3_stmt *statement;

  if (sqlite3_prepare_v2(db, SQL_SELECT_USERS, -1, &statement, NULL) != SQLITE_OK) return false;
  while (sqlite3_step(statement) == SQLITE_ROW) {
    Users_push(users, cstr_from((const char *)sqlite3_column_text(statement, 0)));
  }
  sqlite3_finalize(statement);
  return true;
}
