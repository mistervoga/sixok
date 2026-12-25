/* Load and save the stored mail password. */
#include "account/password.h"

#include <stdlib.h>
#include <string.h>

#include "account/address.h"
#include "account/storage.h"
#include "base/buffer.h"
#include "base/error.h"
#include "pgp/gpg.h"

bool valid_password(const char *p) {
    size_t n = strlen(p);
    if (!n || n > PASSWORD_LIMIT) return false;
    for (; *p; p++) if ((unsigned char)*p < 32 || (unsigned char)*p == 127) return false;
    return true;
}

/* Returns the file name for the mail address (caller frees). */
static char *password_name(const char *email) {
    if (!valid_address(email) || strchr(email, '/')) fail("Unsupported mail address: %s", email);
    Buf name = {0}; printbuf(&name, "%s.gpg", email); return take(&name);
}

char *password_path(const char *home, const char *email) {
    char *name = password_name(email), *path = storage_path(home, name);
    free(name); return path;
}

char *decrypt_password(gpgme_ctx_t ctx, const char *path) {
    gpgme_data_t in, out;
    gcheck(gpgme_data_new_from_file(&in, path, 1), "Cannot read password file");
    gcheck(gpgme_data_new(&out), "Cannot decrypt password");
    gpgme_error_t err = gpgme_op_decrypt(ctx, in, out);
    gpgme_data_release(in); gcheck(err, "Cannot decrypt password");
    char *password = data_string(out);
    if (!valid_password(password)) fail("The stored password is invalid. Set a new one: sixok account password");
    return password;
}

void save_password(gpgme_ctx_t ctx, gpgme_key_t key, const char *home, const char *email, const char *password) {
    gpgme_data_t in, out; gpgme_key_t recipients[] = {key, NULL};
    gcheck(gpgme_data_new_from_mem(&in, password, strlen(password), 0), "Cannot load password");
    gcheck(gpgme_data_new(&out), "Cannot prepare password storage");
    gpgme_error_t err = gpgme_op_encrypt(ctx, recipients, GPGME_ENCRYPT_ALWAYS_TRUST, in, out);
    gpgme_data_release(in); gcheck(err, "Cannot encrypt password");
    char *encrypted = data_string(out), *name = password_name(email);
    storage_save(home, name, encrypted);
    free(encrypted); free(name);
}
