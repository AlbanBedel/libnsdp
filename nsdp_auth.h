#ifndef NSDP_AUTH_H
#define NSDP_AUTH_H

#include "nsdp_types.h"

#define NSDP_AUTH_NONCE_SIZE	4
#define NSDP_AUTH_HASH_SIZE	4

/*
 * Compute the authentication hash used by newer firmwares (e.g. GS108PEv3
 * 2.06.x) in place of the plain text password property. The nonce is read
 * from the switch with the AUTH_NONCE (0x0017) property, the result is sent
 * as the AUTH_HASH (0x0018) property in front of the properties to write.
 */
void nsdp_auth_hash(const nsdp_mac_t mac, const char *password,
                    const uint8_t nonce[NSDP_AUTH_NONCE_SIZE],
                    uint8_t hash[NSDP_AUTH_HASH_SIZE]);

#endif /* NSDP_AUTH_H */
