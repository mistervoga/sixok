/* Load the user's key and check whether keys are usable. */
#include "pgp/key.h"

#include <glib.h>
#include <gpgme.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>


gpgme_key_t find_secret_key(gpgme_ctx_t ctx, const char *id) {
    size_t len = strlen(id);
    if ((len != 16 && len != 40 && len != 64) || strspn(id, "0123456789abcdefABCDEF") != len) return NULL;
    gpgme_key_t key = NULL;
    if (gpgme_get_key(ctx, id, &key, 1) || !key) return NULL;
    if (key->secret && !key->revoked && !key->expired && !key->disabled && key->can_sign) return key;
    gpgme_key_unref(key); return NULL;
}

bool usable_encryption_key(gpgme_key_t key) {
    return key && key->can_encrypt && !key->revoked && !key->expired && !key->disabled && !key->invalid;
}

bool key_matches(gpgme_key_t key, const char *email) {
    if (!usable_encryption_key(key)) return false;
    for (gpgme_user_id_t uid = key->uids; uid; uid = uid->next)
        if (!uid->revoked && !uid->invalid && uid->email && !strcasecmp(uid->email, email) &&
            uid->validity >= GPGME_VALIDITY_FULL) return true;
    return false;
}
