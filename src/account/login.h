/* Load the password; ask for, verify and store it on first use. */
#ifndef SIXOK_ACCOUNT_LOGIN_H
#define SIXOK_ACCOUNT_LOGIN_H

#include <gpgme.h>
#include <stdbool.h>

#include "account/identity.h"
#include "account/prefs.h"

/* Returns the verified mail password. If it is missing, outdated or renew is set, it is asked
 * for in the terminal and stored. The caller wipes and frees it. */
char *login(gpgme_ctx_t ctx, const Identity *id, Pref *prefs, const char *home, bool renew);

#endif
