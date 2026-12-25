/* Thunderbird signature as text and HTML. */
#ifndef SIXOK_ACCOUNT_SIGNATURE_H
#define SIXOK_ACCOUNT_SIGNATURE_H

#include "account/identity.h"

/* Returns the signature as text, converting HTML (caller frees). */
char *plain_signature(const Identity *id);

/* Combines message text and HTML signature into one HTML document (caller frees). */
char *html_body(const char *text, const Identity *id);

#endif
