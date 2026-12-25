/* Outer envelopes according to RFC 3156: signed and encrypted. */
#ifndef SIXOK_MIME_ENVELOPE_H
#define SIXOK_MIME_ENVELOPE_H

#include "account/identity.h"

/* Combines headers and body into an unsigned message (caller frees). */
char *plain_envelope(const Identity *id, const char *body, const char *subject, const char *to);

/* Combines headers, body and OpenPGP signature into the final message (caller frees). */
char *signed_envelope(const Identity *id, const char *body, const char *subject,
                            const char *to, const char *signature, const char *hash);

/* Replaces the content of a signed message with the encrypted one; the headers stay (caller
 * frees). */
char *encrypted_envelope(const char *signed_message, const char *ciphertext);

#endif
