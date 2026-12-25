/* Sign a message. */
#ifndef SIXOK_PGP_SIGN_H
#define SIXOK_PGP_SIGN_H

#include <gpgme.h>

#include "account/identity.h"

/* Signs body and returns the finished message (caller frees). */
char *signed_mail(gpgme_ctx_t ctx, gpgme_key_t key, const Identity *id,
                         const char *body, const char *subject, const char *to);

#endif
