/* Select exactly one recipient key. */
#ifndef SIXOK_PGP_RECIPIENT_H
#define SIXOK_PGP_RECIPIENT_H

#include <gpgme.h>

/* Finds the one trusted key for email (gpgme_key_unref); exits if there is none or more than
 * one. */
gpgme_key_t recipient_key(gpgme_ctx_t ctx, const char *email);

#endif
