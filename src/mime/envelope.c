/* Outer envelopes according to RFC 3156: signed and encrypted. */
#include "mime/envelope.h"

#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "account/address.h"
#include "account/identity.h"
#include "base/buffer.h"
#include "base/error.h"
#include "base/random.h"
#include "mime/canonical.h"
#include "mime/header_text.h"

/* Appends all headers up to and including MIME-Version. */
static void add_headers(Buf *mail, const Identity *id, const char *subject, const char *to) {
    if (!valid_address(id->email)) fail("Invalid sender address in Thunderbird: %s", id->email);
    char msgid[33], date[80]; random_hex(msgid);
    time_t now = time(NULL); struct tm tm;
    if (!gmtime_r(&now, &tm) || !strftime(date, sizeof date, "%a, %d %b %Y %H:%M:%S +0000", &tm)) fail("Cannot create the date.");
    append(mail, "From: "); encoded_header(mail, id->name);
    printbuf(mail, "%s<%s>\r\nTo: ", *id->name ? " " : "", id->email);
    for (const char *p = to; *p; p++) { appendn(mail, p, 1); if (*p == ',') append(mail, "\r\n"); } /* Fold long lists. */
    append(mail, "\r\nSubject: "); encoded_header(mail, subject);
    printbuf(mail, "\r\nDate: %s\r\nMessage-ID: <%s%s>\r\nMIME-Version: 1.0\r\n", date, msgid, strchr(id->email, '@'));
}

char *plain_envelope(const Identity *id, const char *body, const char *subject, const char *to) {
    Buf mail = {0}; add_headers(&mail, id, subject, to); append(&mail, body);
    return take(&mail);
}

char *signed_envelope(const Identity *id, const char *body, const char *subject,
                      const char *to, const char *signature, const char *hash) {
    if (!hash || (strcmp(hash, "SHA256") && strcmp(hash, "SHA384") && strcmp(hash, "SHA512") && strcmp(hash, "SHA224"))) fail("Unexpected signature hash algorithm.");
    char lower[32] = {0};
    for (size_t i = 0; hash[i] && i + 1 < sizeof lower; i++) lower[i] = (char)tolower((unsigned char)hash[i]);
    char *norm = canonical(signature), boundary[33]; random_hex(boundary);
    Buf mail = {0}; add_headers(&mail, id, subject, to);
    printbuf(&mail, "Content-Type: multipart/signed;\r\n protocol=\"application/pgp-signature\"; micalg=pgp-%s;\r\n boundary=\"signed-%s\"\r\n\r\n--signed-%s\r\n", lower, boundary, boundary);
    append(&mail, body);
    printbuf(&mail, "\r\n--signed-%s\r\nContent-Type: application/pgp-signature; name=\"signature.asc\"\r\nContent-Description: OpenPGP digital signature\r\nContent-Disposition: attachment; filename=\"signature.asc\"\r\n\r\n%s\r\n--signed-%s--\r\n", boundary, norm, boundary);
    free(norm); return take(&mail);
}

char *encrypted_envelope(const char *signed_message, const char *ciphertext) {
    const char *mime = strstr(signed_message, "MIME-Version: 1.0\r\n");
    if (!mime) fail("MIME envelope is missing.");
    char boundary[33]; random_hex(boundary);
    Buf out = {0}; appendn(&out, signed_message, (size_t)(mime - signed_message));
    printbuf(&out, "MIME-Version: 1.0\r\nContent-Type: multipart/encrypted;\r\n protocol=\"application/pgp-encrypted\"; boundary=\"encrypted-%s\"\r\n\r\n--encrypted-%s\r\nContent-Type: application/pgp-encrypted\r\n\r\nVersion: 1\r\n\r\n--encrypted-%s\r\nContent-Type: application/octet-stream; name=\"encrypted.asc\"\r\nContent-Disposition: inline; filename=\"encrypted.asc\"\r\n\r\n", boundary, boundary, boundary);
    char *norm = canonical(ciphertext); append(&out, norm); free(norm);
    printbuf(&out, "\r\n--encrypted-%s--\r\n", boundary);
    return take(&out);
}
