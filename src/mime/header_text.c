/* Encode and decode header text according to RFC 2047. */
#include "mime/header_text.h"

#include <ctype.h>
#include <glib.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "base/base64.h"
#include "base/buffer.h"
#include "base/charset.h"
#include "base/error.h"
#include "mime/quoted.h"

/* Checks whether text may appear in a header without encoding. */
static bool plain_ascii(const char *s) {
    if (strlen(s) > 60 || strstr(s, "=?")) return false;
    for (; *s; s++) if (!g_ascii_isalnum(*s) && !strchr(" !?+-/", *s)) return false;
    return true;
}

void encoded_header(Buf *b, const char *s) {
    if (strpbrk(s, "\r\n")) fail("Mail header contains a line break.");
    if (plain_ascii(s)) { append(b, s); return; }
    size_t n = strlen(s), pos = 0;
    do {
        size_t count = n - pos > 42 ? 42 : n - pos;
        while (count && pos + count < n && ((unsigned char)s[pos + count] & 0xc0) == 0x80) count--;
        if (pos) append(b, "\r\n ");
        append(b, "=?UTF-8?B?"); base64(b, (unsigned char *)s + pos, count, false); append(b, "?=");
        pos += count;
    } while (pos < n);
}

char *decode_header(const char *s) {
    Buf out = {0}; const char *p = s; bool last_encoded = false;
    while (*p) {
        const char *start = strstr(p, "=?");
        if (!start) { append(&out, p); break; }
        bool whitespace = true;
        for (const char *q = p; q < start; q++) if (!isspace((unsigned char)*q)) whitespace = false;
        if (!last_encoded || !whitespace) appendn(&out, p, (size_t)(start - p));
        const char *q = strchr(start + 2, '?');
        const char *end = q && q[1] && q[2] == '?' ? strstr(q + 3, "?=") : NULL;
        if (!end || (g_ascii_tolower(q[1]) != 'b' && g_ascii_tolower(q[1]) != 'q')) {
            appendn(&out, start, 2); p = start + 2; last_encoded = false; continue;
        }
        char *charset = slice(start + 2, (size_t)(q - start - 2));
        char *encoded = slice(q + 3, (size_t)(end - q - 3));
        Buf decoded = g_ascii_tolower(q[1]) == 'b' ? decode_base64(encoded) : decode_qp(encoded, true);
        char *text = to_utf8(decoded.s ? decoded.s : "", decoded.len, charset); append(&out, text);
        free(text); free(decoded.s); free(charset); free(encoded);
        p = end + 2; last_encoded = true;
    }
    char *valid = to_utf8(out.s ? out.s : "", out.len, "utf-8"); free(out.s); return valid;
}
