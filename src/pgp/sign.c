/* Sign a message. */
#include "pgp/sign.h"

#include <glib.h>
#include <gpgme.h>
#include <stdlib.h>
#include <string.h>

#include "account/identity.h"
#include "base/error.h"
#include "mime/envelope.h"
#include "pgp/gpg.h"

char *signed_mail(gpgme_ctx_t ctx, gpgme_key_t key, const Identity *id,
                         const char *body, const char *subject, const char *to) {
    gpgme_data_t in, out;
    gcheck(gpgme_signers_add(ctx, key), "Cannot select signing key");
    gcheck(gpgme_data_new_from_mem(&in, body, strlen(body), 0), "Cannot load message");
    gcheck(gpgme_data_new(&out), "Cannot prepare signature");
    gpgme_error_t err = gpgme_op_sign(ctx, in, out, GPGME_SIG_MODE_DETACH);
    gpgme_data_release(in); gcheck(err, "Cannot sign message");
    gpgme_sign_result_t result = gpgme_op_sign_result(ctx);
    if (!result || !result->signatures || result->invalid_signers) fail("No valid OpenPGP signature was created.");
    const char *hash = gpgme_hash_algo_name(result->signatures->hash_algo);
    char *signature = data_string(out);
    char *mail = signed_envelope(id, body, subject, to, signature, hash);
    free(signature); return mail;
}
