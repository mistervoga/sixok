/* Build the MIME body from message text and signature. */
#include "mime/body.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "account/identity.h"
#include "account/signature.h"
#include "base/base64.h"
#include "base/buffer.h"
#include "base/random.h"
#include "mime/canonical.h"

char *mime_body(const char *text, const Identity *id, char **plain_out) {
    char *sig = plain_signature(id);
    Buf plain = {0}; append(&plain, text);
    if (*sig) { append(&plain, "\n\n"); if (id->separator) append(&plain, "-- \n"); append(&plain, sig); }
    append(&plain, "\n"); free(sig);
    *plain_out = take(&plain);
    char *normalized = canonical(*plain_out);
    Buf mime = {0}; char boundary[33]; random_hex(boundary);
    if (id->html && *id->signature) printbuf(&mime, "Content-Type: multipart/alternative; boundary=\"alt-%s\"\r\n\r\n--alt-%s\r\n", boundary, boundary);
    append(&mime, "Content-Type: text/plain; charset=UTF-8\r\nContent-Transfer-Encoding: base64\r\n\r\n");
    base64(&mime, (unsigned char *)normalized, strlen(normalized), true); free(normalized);
    if (id->html && *id->signature) {
        char *document = html_body(text, id), *norm_html = canonical(document);
        printbuf(&mime, "\r\n--alt-%s\r\nContent-Type: text/html; charset=UTF-8\r\nContent-Transfer-Encoding: base64\r\n\r\n", boundary);
        base64(&mime, (unsigned char *)norm_html, strlen(norm_html), true);
        printbuf(&mime, "\r\n--alt-%s--\r\n", boundary);
        free(document); free(norm_html);
    }
    return take(&mime);
}
