/* GPGME context and shared helpers. */
#include "pgp/gpg.h"

#include <glib.h>
#include <gpgme.h>
#include <locale.h>
#include <stddef.h>
#include <string.h>

#include "base/buffer.h"
#include "base/error.h"

void gcheck(gpgme_error_t error, const char *action) {
    if (error) fail("%s: %s", action, gpgme_strerror(error));
}

gpgme_ctx_t context(void) {
    gpgme_ctx_t ctx;
    gcheck(gpgme_new(&ctx), "Cannot initialize GnuPG");
    gcheck(gpgme_set_protocol(ctx, GPGME_PROTOCOL_OpenPGP), "Cannot select OpenPGP");
    gpgme_set_armor(ctx, 1);
    gpgme_set_locale(ctx, LC_CTYPE, setlocale(LC_CTYPE, NULL));
    return ctx;
}

char *data_string(gpgme_data_t data) {
    size_t n = 0; char *raw = gpgme_data_release_and_get_mem(data, &n);
    if (!raw) fail("GnuPG returned no output.");
    if (memchr(raw, '\0', n)) fail("GnuPG returned unexpected binary output.");
    Buf b = {0}; appendn(&b, raw, n); explicit_bzero(raw, n); gpgme_free(raw);
    return take(&b);
}
