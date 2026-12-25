/* GPGME context and shared helpers. */
#ifndef SIXOK_PGP_GPG_H
#define SIXOK_PGP_GPG_H

#include <gpgme.h>

/* Exits with "action: reason" if error is set. */
void gcheck(gpgme_error_t error, const char *action);

/* Creates an OpenPGP context with armored output (gpgme_release). */
gpgme_ctx_t context(void);

/* Releases data and returns its content as a string (caller frees). */
char *data_string(gpgme_data_t data);

#endif
