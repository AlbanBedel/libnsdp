#include <string.h>

#include "nsdp_auth.h"

void nsdp_auth_hash(const nsdp_mac_t mac, const char *password,
                    const uint8_t nonce[NSDP_AUTH_NONCE_SIZE],
                    uint8_t hash[NSDP_AUTH_HASH_SIZE])
{
  const uint8_t *m = mac, *n = nonce;
  uint8_t p[16] = {};

  /* Only the first 16 characters of the password are used */
  strncpy((char *)p, password, sizeof(p));

  hash[0] = m[1] ^ m[5] ^ p[1] ^ p[7] ^ p[9]  ^ p[13] ^ n[2] ^ n[3];
  hash[1] = m[0] ^ m[4] ^ p[2] ^ p[6] ^ p[10] ^ p[14] ^ n[1] ^ n[3];
  hash[2] = m[2] ^ m[3] ^ p[0] ^ p[5] ^ p[8]  ^ p[12] ^ n[0] ^ n[2];
  hash[3] = m[4] ^ m[5] ^ p[3] ^ p[4] ^ p[11] ^ p[15] ^ n[0] ^ n[1];
}
