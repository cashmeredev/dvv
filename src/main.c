#include <stdio.h>
#include <stdlib.h>
#define HTTPSERVER_IMPL
#include "httpserver.h"
#include "string.h"
#define i_import
#include "stc/cstr.h"
#define i_import
#include "stc/csview.h"
#include "db.h"
#include "template.h"
#include <stdbool.h>
#include "sign.h"
#include "form.h"

typedef enum {
  HTTP_OK          = 200,
  HTTP_SEE_OTHER   = 303, // Post, Redirect, Get
  HTTP_BAD_REQUEST = 400, // Invalid Input
  HTTP_CONFLICT    = 409, // username is taken
  HTTP_NOT_FOUND   = 404,
} http_status;

// NOTE: this function is a helper to print private and public key.
// FIXME: remove or disable when dvv is used in prod
static void print_hex(const char *label, const uint8_t *bytes, size_t length)
{
  printf("%s: ", label);
  for (size_t index = 0; index < length; index++)
    {
      printf("%02x", bytes[index]);
    }
  printf("\n");
  if (fflush(stdout) != 0) {
    printf("ERROR: could not flush to stdout");
  }
}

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
    // TODO: replace localhost with domain from config.toml
    http_response_header(response, "Location", "http://localhost:8000");
    http_response_header(response, "Content-Type", "text/html; charset=utf-8");
    break;

  /* 40x */
  case HTTP_BAD_REQUEST:
    http_response_header(response, "Content-Type", "text/html; charset=utf-8");
    http_response_header(response, "Cache-Control", "no-store");
    http_response_body(response, cstr_str(&page), (int)cstr_size(&page));
    break;
  case HTTP_NOT_FOUND:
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

  // TODO: make user handler generic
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

      // FIXME: change to secure way to generate and store secret/public key
      uint8_t secret_key[64];
      uint8_t public_key[32];
      if (!generate_keys(secret_key, public_key))
        {
          if (fflush(stdout) != 0) {
            printf("failed to generate keys\n");
          }
        }
      print_hex("public_key", public_key, sizeof(public_key));
      print_hex("secret_key", secret_key, sizeof(secret_key));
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
      if (!db_insert_user(&user, &username, &description))
        {
          cstr_drop(&username);
          cstr_drop(&description);
          cstr bad_request = render_error(HTTP_BAD_REQUEST);
          respond(request, HTTP_BAD_REQUEST, bad_request);
          return;
        }

      respond(request, HTTP_SEE_OTHER, render_respond_user(&user));
      cstr_drop(&username);
      cstr_drop(&description);
    }
  else
    {
      /* respond with 404 not found for any other page */
      cstr not_found = render_error(HTTP_NOT_FOUND);
      respond(request, HTTP_NOT_FOUND, not_found);
    }

}

const int PORT = 8000;

int main(void)
{
  if (!db_open())
    {
      return 1;
    }
  struct http_server_s *server = http_server_init(PORT, handle_request);
  printf("starting dvv webserver");
  fflush(stdout);
  http_server_listen(server);
  return 0;
}
