#include <assert.h>
#include <glib.h>
#include <gpgme.h>
#include <libxml/tree.h>
#include <libxml/parser.h>
#include <locale.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "account/identity.h"
#include "account/json.h"
#include "base/buffer.h"
#include "base/file.h"
#include "base/memory.h"
#include "base/text.h"
#include "mime/attach.h"
#include "mime/body.h"
#include "mime/envelope.h"
#include "mime/header_text.h"
#include "pgp/encrypt.h"
#include "pgp/gpg.h"
#include "pgp/key.h"
#include "pgp/sign.h"

#define ACCOUNT "test@example.net"

int main(int argc, char **argv) {
    assert(argc >= 2);
    setlocale(LC_CTYPE, "");
    Identity id = {.email = ACCOUNT, .name = "Test Person", .signature = "<!DOCTYPE html><html><head><style>.x {color:red}</style></head><body><div>Grüße<br>Test</div><a href=\"https://example.org\">Contact</a></body></html>",
                   .html = true, .separator = true, .host = "smtp.example.org", .user = ACCOUNT, .port = 465, .tls = 3,
                   .imap_host = "imap.example.org", .imap_user = ACCOUNT, .imap_port = 993, .imap_tls = 3};
    if (!strcmp(argv[1], "build") || !strcmp(argv[1], "encrypted-wrap")) {
        char *plain = NULL, *text = mime_body("Hello <World> & Grüße 🌞\nSecond line", &id, &plain);
        Attachment *files = NULL;
        if (argc > 2) add_attachment(&files, argv[2]);
        char *body = with_attachments(text, files);
        char *path = path_join(getenv("TEST_FOLDER"), "body.mime");
        FILE *f = fopen(path, "wb"); assert(f);
        assert(fwrite(body, 1, strlen(body), f) == strlen(body)); assert(!fclose(f));
        char *mail = signed_envelope(&id, body, "Äöü with a very long subject 🌞 äöü äöü äöü äöü äöü äöü äöü äöü äöü", "test@example.org", "-----BEGIN PGP SIGNATURE-----\nTest placeholder\n-----END PGP SIGNATURE-----\n", "SHA256");
        if (!strcmp(argv[1], "encrypted-wrap")) {
            char *encrypted = encrypted_envelope(mail, "-----BEGIN PGP MESSAGE-----\nTest placeholder\n-----END PGP MESSAGE-----\n");
            free(mail); mail = encrypted;
        }
        fputs(mail, stdout);
        free(body); free(text); free(plain); free(mail); free(path);
        while (files) { Attachment *next = files->next; free(files->path); free(files); files = next; }
    } else if (!strcmp(argv[1], "crypto-live")) {
        const char *own_fpr = getenv("MAIL_TEST_OWN_FPR"), *recipient = "person@example.org";
        assert(own_fpr);
        id.key = (char *)own_fpr;
        gpgme_check_version(NULL); gpgme_ctx_t ctx = context();
        gpgme_key_t own = find_secret_key(ctx, id.key);
        char *plain = NULL, *body = mime_body("Secret Grüße 🌞", &id, &plain);
        char *signed_message = signed_mail(ctx, own, &id, body, "Encryption test", recipient);
        gpgme_key_t *keys = encryption_keys(ctx, own, id.email, recipient);
        char *encrypted = encrypt_mail(ctx, keys, signed_message); free_keys(keys);
        fputs(encrypted, stdout);
        free(plain); free(body); free(signed_message); free(encrypted);
        gpgme_key_unref(own); gpgme_release(ctx);
    }
    else if (!strcmp(argv[1], "units")) {
        const char *json = "\"Gr\\u00fc\\u00dfe \\ud83c\\udf1e\\n\\\"Text\\\"\"";
        char *decoded = json_string(&json); assert(!strcmp(decoded, "Grüße 🌞\n\"Text\"")); free(decoded);
        decoded = decode_header("=?ISO-8859-1?Q?Gr=FC=DFe?= =?UTF-8?B?IPCfjJ4=?=");
        assert(!strcmp(decoded, "Grüße 🌞")); free(decoded);
        free(decode_header("=?UTF-8?B?kaputt!!?="));
        struct _gpgme_user_id uid = {.email = "person@example.org", .validity = GPGME_VALIDITY_FULL};
        struct _gpgme_key key = {.can_encrypt = 1, .uids = &uid};
        assert(key_matches(&key, "person@example.org"));
        assert(!key_matches(&key, "other@example.org"));
        uid.validity = GPGME_VALIDITY_UNKNOWN;
        assert(!key_matches(&key, "person@example.org"));
        uid.validity = GPGME_VALIDITY_FULL;
        uid.revoked = 1; assert(!key_matches(&key, "person@example.org")); uid.revoked = 0;
        key.expired = 1; assert(!usable_encryption_key(&key)); key.expired = 0;
        key.disabled = 1; assert(!usable_encryption_key(&key));
        puts("PASS: Unicode, MIME headers, broken Base64 and key policy");
    } else return 2;
    xmlCleanupParser(); return 0;
}
