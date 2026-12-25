/* Build the MIME body from message text and signature. */
#ifndef SIXOK_MIME_BODY_H
#define SIXOK_MIME_BODY_H

#include "account/identity.h"

/* Builds the MIME body with text and signature, plus an HTML version for HTML signatures.
 * *plain_out receives the text version; the caller frees both. */
char *mime_body(const char *text, const Identity *id, char **plain_out);

#endif
