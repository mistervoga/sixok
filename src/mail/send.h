/* Compose, sign and send a message. */
#ifndef SIXOK_MAIL_SEND_H
#define SIXOK_MAIL_SEND_H

#include <gpgme.h>

#include "account/identity.h"
#include "mail/options.h"

/* Asks for missing details, checks keys and attachments, reads the text, signs, optionally
 * encrypts and sends. Requires confirmation in a terminal. */
void mail_send(gpgme_ctx_t ctx, const Identity *id, const char *password, MailOptions *o);

#endif
