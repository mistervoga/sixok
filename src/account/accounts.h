/* Choose between the Thunderbird accounts. */
#ifndef SIXOK_ACCOUNT_ACCOUNTS_H
#define SIXOK_ACCOUNT_ACCOUNTS_H

#include "account/prefs.h"

/* Returns the key prefix of the identity for email, e.g. "mail.identity.id1." (caller frees). */
char *find_identity(Pref *prefs, const char *email);

/* Returns the account chosen with "sixok account", otherwise the Thunderbird default (caller
 * frees). "" if there is none. */
char *current_account(Pref *prefs, const char *home);

/* Stores email as the active account. */
void save_account(const char *home, const char *email);

/* Resolves a list number or a mail address (caller frees). Prints the list and exits if it is
 * unknown. */
char *resolve_account(Pref *prefs, const char *choice, const char *current);

/* Prints the list and asks for a number (caller frees). Enter keeps current. */
char *pick_account(Pref *prefs, const char *current);

/* Prints all accounts with numbers to stdout; "*" marks current. */
void list_accounts(Pref *prefs, const char *current);

#endif
