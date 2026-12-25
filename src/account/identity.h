/* Sender, signature and servers of a Thunderbird account. */
#ifndef SIXOK_ACCOUNT_IDENTITY_H
#define SIXOK_ACCOUNT_IDENTITY_H

#include <stdbool.h>

#include "account/prefs.h"

typedef struct {
    char *email, *name, *signature, *key, *host, *user;
    char *imap_host, *imap_user;
    int port, tls;
    int imap_port, imap_tls;
    bool html, separator;
} Identity;

/* Reads everything about the account email. Release with free_identity. */
Identity identity_from(Pref *prefs, const char *email);

/* Frees all fields of the identity. */
void free_identity(Identity *id);

#endif
