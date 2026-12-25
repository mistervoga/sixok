/* Encrypt a signed message for all recipients. */
#include "pgp/encrypt.h"

#include <glib.h>
#include <gpgme.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "base/error.h"
#include "base/memory.h"
#include "base/text.h"
#include "mime/envelope.h"
#include "pgp/gpg.h"
#include "pgp/key.h"
#include "pgp/recipient.h"

gpgme_key_t *encryption_keys(gpgme_ctx_t ctx, gpgme_key_t own_key, const char *own_email, const char *to) {
    if (!usable_encryption_key(own_key)) fail("Your own key cannot encrypt; you could not read the sent copy.");
    size_t count = 2, used = 1;
    for (const char *p = to; *p; p++) if (*p == ',') count++;
    gpgme_key_t *keys = alloc((count + 1) * sizeof *keys);
    keys[0] = own_key; gpgme_key_ref(own_key);
    char *list = copy(to), *save = NULL;
    for (char *p = strtok_r(list, ",", &save); p; p = strtok_r(NULL, ",", &save)) {
        char *email = trim(p);
        if (!strcasecmp(email, own_email)) continue;
        gpgme_key_t key = recipient_key(ctx, email);
        bool duplicate = false;
        for (size_t i = 0; i < used; i++)
            if (!strcasecmp(keys[i]->subkeys->fpr, key->subkeys->fpr)) duplicate = true;
        if (duplicate) gpgme_key_unref(key); else keys[used++] = key;
    }
    free(list); return keys;
}

void free_keys(gpgme_key_t *keys) {
    for (size_t i = 0; keys && keys[i]; i++) gpgme_key_unref(keys[i]);
    free(keys);
}

char *encrypt_mail(gpgme_ctx_t ctx, gpgme_key_t *keys, const char *signed_message) {
    const char *entity = strstr(signed_message, "MIME-Version: 1.0\r\n");
    if (!entity) fail("Signed MIME message is missing.");
    entity += strlen("MIME-Version: 1.0\r\n");
    gpgme_data_t in, out;
    gcheck(gpgme_data_new_from_mem(&in, entity, strlen(entity), 0), "Cannot load signed message");
    gcheck(gpgme_data_new(&out), "Cannot prepare encryption");
    /* GnuPG already confirmed the keys in recipient_key. */
    gpgme_error_t err = gpgme_op_encrypt(ctx, keys, GPGME_ENCRYPT_ALWAYS_TRUST | GPGME_ENCRYPT_NO_ENCRYPT_TO, in, out);
    gpgme_data_release(in);
    gcheck(err, "Cannot encrypt message, nothing was sent");
    gpgme_encrypt_result_t result = gpgme_op_encrypt_result(ctx);
    if (!result || result->invalid_recipients) fail("Could not encrypt for all recipients.");
    char *ciphertext = data_string(out), *mail = encrypted_envelope(signed_message, ciphertext);
    free(ciphertext); return mail;
}
