#include "monocypher-ed25519.h"
#include <stdint.h>
#include <sys/random.h>
#include <stdbool.h>
#include <string.h>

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

/* signs the url of one project */
static inline void sign_project(const uint8_t secret_key[64], const char *project_url,
                         uint8_t signature[64])
{
  crypto_ed25519_sign(signature, secret_key,
                      (const uint8_t *)project_url, strlen(project_url));
}

/* /\* checks the signature found in a project *\/ */
static inline bool verify_project(const uint8_t public_key[32], const char *project_url,
                           const uint8_t signature[64])
{
  return crypto_ed25519_check(signature, public_key,
                              (const uint8_t *)project_url, strlen(project_url)) == 0;
}


static inline bool hex_to_bytes(const char *hex, uint8_t *out, size_t n)
{
  if (strlen(hex) != n * 2)
    return false;
  for (size_t i = 0; i < n; i++)
    if (sscanf(&hex[i * 2], "%2hhx", &out[i]) != 1)
      return false;
  return true;
}

static inline bool verify_hex(const char *public_key_hex, const char *message, const char *signature_hex) {
  uint8_t public_key[32];
  uint8_t signature[64];
  if (!hex_to_bytes(public_key_hex, public_key, sizeof(public_key))) return false;
  if (!hex_to_bytes(signature_hex, signature, sizeof(signature))) return false;
  return verify_project(public_key, message, signature);
}
