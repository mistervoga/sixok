/* Select exactly one recipient key. */
#include "pgp/recipient.h"

#include <glib.h>
#include <gpgme.h>
#include <stdbool.h>
#include <stddef.h>
#include <strings.h>

#include "base/error.h"
#include "pgp/gpg.h"
#include "pgp/key.h"

gpgme_key_t recipient_key(gpgme_ctx_t ctx, const char *email) {
    gcheck(gpgme_op_keylist_start(ctx, email, 0), "Cannot search for recipient key");
    gpgme_key_t selected = NULL, key = NULL; size_t matches = 0;
    gpgme_error_t err;
    while (!(err = gpgme_op_keylist_next(ctx, &key))) {
        if (key_matches(key, email)) {
            matches++;
            if (!selected) { selected = key; key = NULL; }
        }
        if (key) gpgme_key_unref(key);
    }
    gcheck(gpgme_op_keylist_end(ctx), "Cannot finish key search");
    if (gpgme_err_code(err) != GPG_ERR_EOF) gcheck(err, "Key search failed");
    if (!matches) fail("No trusted key for %s. Import it: gpg --import FILE; confirm it after checking: gpg --quick-lsign-key FINGERPRINT", email);
    if (matches > 1) fail("More than one matching key for %s in GnuPG.", email);
    return selected;
}
