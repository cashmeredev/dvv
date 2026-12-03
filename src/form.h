#include <stdio.h>
#include <stdbool.h>
#define i_import
#include "stc/cstr.h"
#define i_import
#include "stc/csview.h"

static int hex_value(char character)
{
  if (character >= '0' && character <= '9') return character - '0';
  if (character >= 'a' && character <= 'f') return character - 'a' + 10;
  if (character >= 'A' && character <= 'F') return character - 'A' + 10;
  return -1;
}

static bool form_decode(csview encoded, cstr *decoded)
{
  for (c_range(index, encoded.size))
    {
      char character = encoded.buf[index];
      if (character == '+')
        {
          cstr_append_n(decoded, " ", 1);
        }
      else if (character == '%')
        {
          if (index + 2 >= encoded.size) return false;
          int high = hex_value(encoded.buf[index + 1]);
          int low  = hex_value(encoded.buf[index + 2]);
          if (high < 0 || low < 0) return false;
          char byte = (char)(high * 16 + low);
          cstr_append_n(decoded, &byte, 1);
          index += 2;
        }
      else
        {
          cstr_append_n(decoded, &character, 1);
        }
    }
  return true;
}

static bool form_get(csview body, const char *key, cstr *value)
{
  csview rest = body;
  while (rest.size > 0)
    {
      isize_t amp_pos = csview_find(rest, "&");
      csview pair = (amp_pos == c_NPOS) ? rest : csview_subview(rest, 0, amp_pos);

      isize_t equals_pos = csview_find(pair, "=");
      if (equals_pos != c_NPOS)
        {
          csview name = csview_subview(pair, 0, equals_pos);
          if (csview_equals(name, key))
            {
              csview raw_value = csview_subview(pair, equals_pos + 1, pair.size - equals_pos - 1);
              return form_decode(raw_value, value);
            }
        }

      if (amp_pos == c_NPOS) break;
      rest = csview_subview(rest, amp_pos + 1, rest.size - amp_pos - 1);
    }
  return false;
}
