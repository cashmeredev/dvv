#include <stdio.h>
#include <stdlib.h>
#define HTTPSERVER_IMPL
#include "httpserver.h"
#include "string.h"
#define i_import
#include "stc/cstr.h"
#define i_import
#include "stc/csview.h"
#include "sign.h"
#include "db.h"
#include "template.h"
#include <stdbool.h>
#include "form.h"

typedef enum {
  HTTP_OK          = 200,
  HTTP_SEE_OTHER   = 303, // Post, Redirect, Get
  HTTP_BAD_REQUEST = 400, // Invalid Input
  HTTP_FORBIDDEN   = 403,
  HTTP_NOT_FOUND   = 404,
  HTTP_CONFLICT    = 409, // username is taken
} http_status;

static void respond(struct http_request_s *request, http_status status, cstr page)
{
  struct http_response_s *response = http_response_init();
  http_response_status(response, (int)status);
  switch (status) {

  /* 20x */
  case HTTP_OK:
    http_response_header(response, "Content-Type", "text/html; charset=utf-8");
    http_response_header(response, "Cache-Control", "no-store");
    http_response_body(response, cstr_str(&page), (int)cstr_size(&page));
    break;

  /* 30x */
  case HTTP_SEE_OTHER:
    // TODO: rename page to better variable
    http_response_header(response, "Location", cstr_str(&page));
    http_response_header(response, "Content-Type", "text/html; charset=utf-8");
    break;

  /* 40x */
  case HTTP_BAD_REQUEST: // 400
    http_response_header(response, "Content-Type", "text/html; charset=utf-8");
    http_response_header(response, "Cache-Control", "no-store");
    http_response_body(response, cstr_str(&page), (int)cstr_size(&page));
    break;
  case HTTP_FORBIDDEN: // 403
    http_response_header(response, "Content-Type", "text/html; charset=utf-8");
    http_response_header(response, "Cache-Control", "no-store");
    http_response_body(response, cstr_str(&page), (int)cstr_size(&page));
    break;
  case HTTP_NOT_FOUND: // 404
    http_response_header(response, "Content-Type", "text/html; charset=utf-8");
    http_response_header(response, "Cache-Control", "no-store");
    http_response_body(response, cstr_str(&page), (int)cstr_size(&page));
    break;
  case HTTP_CONFLICT:
    http_response_header(response, "Content-Type", "text/html; charset=utf-8");
    http_response_header(response, "Cache-Control", "no-store");
    http_response_body(response, cstr_str(&page), (int)cstr_size(&page));
    break;
  }
  http_respond(request, response);
  cstr_drop(&page);
}

void handle_request(struct http_request_s *request)
{

  /* get http method and target */
  struct http_string_s raw_method = http_request_method(request);
  struct http_string_s raw_target = http_request_target(request);
  csview method = c_sv(raw_method.buf, raw_method.len);
  csview target = c_sv(raw_target.buf, raw_target.len);

  if (csview_equals(method, "GET") && csview_equals(target, "/"))
    {
      cstr index = render_index("Don't vouch, VERIFY!");
      respond(request, HTTP_OK, index);
    }

  else if (csview_equals(method, "GET") && csview_starts_with(target, "/@"))
    {
      csview username_sv = csview_subview(target, 2, target.size - 2);
      cstr name = cstr_from_sv(username_sv);
      User user = {0};
      bool found = db_query_user(&name, &user);
      if (!found)
      {
        cstr not_found = render_error(HTTP_NOT_FOUND);
        respond(request, HTTP_NOT_FOUND, not_found);
        return;
      }
      cstr render = render_user(&user);
      respond(request, HTTP_OK, render);
    }

  else if (csview_equals(method, "GET") && csview_equals(target, "/create"))
    {
      cstr create_user = render_create_user();
      respond(request, HTTP_OK, create_user);
    }
  else if (csview_equals(method, "POST") && csview_equals(target, "/create"))
    {
      struct http_string_s raw_body = http_request_body(request);
      csview body = c_sv(raw_body.buf, raw_body.len);

      cstr username = cstr_init();
      cstr description = cstr_init();
      if (
          !form_get(body, "username", &username) || cstr_is_empty(&username) || \
          !form_get(body, "description", &description) || cstr_is_empty(&description)
         )
        {
          cstr_drop(&username);
          cstr_drop(&description);
          cstr bad_request = render_error(HTTP_BAD_REQUEST);
          respond(request, HTTP_BAD_REQUEST, bad_request);
          return;
        }

      User user;
      cstr sk = cstr_init();
      if (!db_insert_user(&user, &username, &description, &sk))
        {
          cstr_drop(&username);
          cstr_drop(&description);
          cstr_drop(&sk);
          cstr bad_request = render_error(HTTP_BAD_REQUEST);
          respond(request, HTTP_BAD_REQUEST, bad_request);
          return;
        }

      respond(request, HTTP_OK, render_respond_user(&user, &sk));
      cstr_drop(&username);
      cstr_drop(&description);
      cstr_drop(&sk);
    }

  else if (csview_equals(method, "GET") && csview_equals(target, "/add"))
    {
      cstr add_project = render_add_project();
      respond(request, HTTP_OK, add_project);
    }
  else if (csview_equals(method, "POST") && csview_equals(target, "/add"))
    {
      struct http_string_s raw_body = http_request_body(request);
      csview body = c_sv(raw_body.buf, raw_body.len);

      cstr username = cstr_init();
      cstr project_name = cstr_init();
      cstr url = cstr_init();
      cstr signature = cstr_init();
      if (
          !form_get(body, "username", &username) || cstr_is_empty(&username) || \
          !form_get(body, "name", &project_name) || cstr_is_empty(&project_name) || \
          !form_get(body, "url", &url) || cstr_is_empty(&url)    || \
          !form_get(body, "signature", &signature) || cstr_is_empty(&signature)
         )
        {
          cstr_drop(&username);
          cstr_drop(&project_name);
          cstr_drop(&url);
          cstr_drop(&signature);
          cstr bad_request = render_error(HTTP_BAD_REQUEST);
          respond(request, HTTP_BAD_REQUEST, bad_request);
          return;
        }

      if (!db_insert_project(&username, &project_name, &url, &signature))
        {
          cstr_drop(&username);
          cstr_drop(&project_name);
          cstr_drop(&url);
          cstr_drop(&signature);
          cstr bad_request = render_error(HTTP_BAD_REQUEST);
          respond(request, HTTP_BAD_REQUEST, bad_request);
          return;
        }

      respond(request, HTTP_SEE_OTHER, cstr_from_fmt("/@%s", cstr_str(&username)));

      cstr_drop(&username);
      cstr_drop(&project_name);
      cstr_drop(&url);
      cstr_drop(&signature);
    }
  else if (csview_equals(method, "GET") && csview_equals(target, "/delete")) {
    cstr delete_project = render_delete_project();
    respond(request, HTTP_OK, delete_project);
  }
  else if (csview_equals(method, "POST") && csview_equals(target, "/delete")) {
    struct http_string_s raw_body = http_request_body(request);
    csview body = c_sv(raw_body.buf, raw_body.len);

    cstr username  = cstr_init();
    cstr url       = cstr_init();
    cstr signature = cstr_init();

    if (!form_get(body, "username", &username)   || cstr_is_empty(&username) || \
        !form_get(body, "url", &url)             || cstr_is_empty(&url)      || \
        !form_get(body, "signature", &signature) || cstr_is_empty(&signature))
      {
        cstr_drop(&username);
        cstr_drop(&url);
        cstr_drop(&signature);
        cstr bad_request = render_error(HTTP_BAD_REQUEST);
        respond(request, HTTP_FORBIDDEN, bad_request);
        return;
      }
    User user;
    if (!db_query_user(&username, &user))
      {
        cstr_drop(&username);
        cstr_drop(&url);
        cstr_drop(&signature);
        cstr not_found = render_error(HTTP_NOT_FOUND);
        respond(request, HTTP_NOT_FOUND, not_found);
        return;
      }
    User_drop(&user);

    cstr message = cstr_from_fmt("delete:%s", cstr_str(&url));
    bool authorized = verify_hex(cstr_str(&user.public_key), cstr_str(&message), cstr_str(&signature));
    cstr_drop(&message);
    if (!authorized) {
      cstr_drop(&username);
      cstr_drop(&url);
      cstr_drop(&signature);
      cstr forbidden = render_error(HTTP_FORBIDDEN);
      respond(request, HTTP_FORBIDDEN, forbidden);
      return;
    }

    if (!db_delete_project(&username, &url))
      {
        cstr_drop(&username);
        cstr_drop(&url);
        cstr_drop(&signature);
        cstr not_found = render_error(HTTP_NOT_FOUND);
        respond(request, HTTP_NOT_FOUND, not_found);
        return;
      }
      respond(request, HTTP_SEE_OTHER, cstr_from_fmt("/@%s", cstr_str(&username)));
      cstr_drop(&username);
      cstr_drop(&url);
      cstr_drop(&signature);
      return;
  }
  else
    {
      /* respond with 404 not found for any other page */
      cstr not_found = render_error(HTTP_NOT_FOUND);
      respond(request, HTTP_NOT_FOUND, not_found);
    }

}

int main(int argc, char *argv[])
{
  const char *program_name = argv[0];
  if (argc != 3) {
    // TODO: allow ipv4 address only
    fprintf(stderr, "Usage: %s <address> <PORT>\n", program_name);
    return 1;
  }
  const char *address = argv[1];
  char *end;
  long port = strtol(argv[2], &end, 10);
  if (end == argv[2] || *end != '\0' || port < 1 || port > 665535) {
    fprintf(stderr, "Invalid port: %s\n", argv[2]);
    return 1;
  }

  if (!db_open())
    {
      return 1;
    }
  struct http_server_s *server = http_server_init((int)port, handle_request);
  printf("starting webserver on %s:%d\n", address, (int)port);
  http_server_listen_addr(server, address);
  return 0;
}
