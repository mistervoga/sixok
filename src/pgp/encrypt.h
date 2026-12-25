/* Encrypt a signed message for all recipients. */
#ifndef SIXOK_PGP_ENCRYPT_H
#define SIXOK_PGP_ENCRYPT_H

#include <gpgme.h>

/* Collects the user's own key and all recipient keys without duplicates. NULL-terminated,
 * release with free_keys. Exits if a key is missing. */
gpgme_key_t *encryption_keys(gpgme_ctx_t ctx, gpgme_key_t own_key, const char *own_email, const char *to);

/* Frees a key list; NULL is allowed. */
void free_keys(gpgme_key_t *keys);

/* Encrypts a signed message for all keys (caller frees). */
char *encrypt_mail(gpgme_ctx_t ctx, gpgme_key_t *keys, const char *signed_message);

#endif
