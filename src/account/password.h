/* Load and save the stored mail password. */
#ifndef SIXOK_ACCOUNT_PASSWORD_H
#define SIXOK_ACCOUNT_PASSWORD_H

#include <gpgme.h>
#include <stdbool.h>

#define PASSWORD_LIMIT 256

/* Checks the length and rejects control characters. */
bool valid_password(const char *p);

/* Returns the path of the password file for a mail address (caller frees). */
char *password_path(const char *home, const char *email);

/* Decrypts the password file with GnuPG. The caller wipes and frees the result. */
char *decrypt_password(gpgme_ctx_t ctx, const char *path);

/* Stores the password of the account email, encrypted for key. */
void save_password(gpgme_ctx_t ctx, gpgme_key_t key, const char *home, const char *email, const char *password);

#endif
