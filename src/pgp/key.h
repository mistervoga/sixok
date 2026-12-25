/* Load the user's key and check whether keys are usable. */
#ifndef SIXOK_PGP_KEY_H
#define SIXOK_PGP_KEY_H

#include <gpgme.h>
#include <stdbool.h>

/* Loads one of the user's signing keys by key ID or fingerprint (gpgme_key_unref). NULL if it
 * is missing from GnuPG, expired or revoked. */
gpgme_key_t find_secret_key(gpgme_ctx_t ctx, const char *id);

/* Checks that the key can encrypt and is neither expired nor revoked. */
bool usable_encryption_key(gpgme_key_t key);

/* Checks that the key is usable and that GnuPG trusts its binding to email. */
bool key_matches(gpgme_key_t key, const char *email);

#endif
