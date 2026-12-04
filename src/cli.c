#include <stdio.h>
#include "sign.h"
#define i_import
#include "stc/cstr.h"
#include "stc/csview.h"

int main(int argc, char *argv[])
{
  if (argc != 3) {
    fprintf(stderr, "Usage: ./sign <sk.dvv> <project-url>\n");
    return 1;
  }
  cstr file = cstr_from_file(argv[1]);
  cstr hex  = cstr_from_sv(csview_trim(cstr_sv(&file)));
  uint8_t secret_key[64];
  uint8_t signature[64];
  hex_to_bytes(cstr_str(&hex), secret_key, 64);
  sign_project(secret_key, argv[2], signature);

  for (c_range(i, c_countof(signature)))
    printf("%02x", signature[i]);
  return 0;
}
