/* Decode JSON strings from prefs.js. */
#include "account/json.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

#include "base/buffer.h"
#include "base/error.h"

/* Appends a Unicode character as UTF-8. */
static void utf8(Buf *b, unsigned c) {
    unsigned char out[4]; size_t n;
    if (!c || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff)) fail("Invalid Unicode character in prefs.js.");
    if (c < 0x80) { out[0] = (unsigned char)c; n = 1; }
    else if (c < 0x800) { out[0] = (unsigned char)(0xc0 | (c >> 6)); out[1] = (unsigned char)(0x80 | (c & 63)); n = 2; }
    else if (c < 0x10000) { out[0] = (unsigned char)(0xe0 | (c >> 12)); out[1] = (unsigned char)(0x80 | ((c >> 6) & 63)); out[2] = (unsigned char)(0x80 | (c & 63)); n = 3; }
    else { out[0] = (unsigned char)(0xf0 | (c >> 18)); out[1] = (unsigned char)(0x80 | ((c >> 12) & 63)); out[2] = (unsigned char)(0x80 | ((c >> 6) & 63)); out[3] = (unsigned char)(0x80 | (c & 63)); n = 4; }
    appendn(b, out, n);
}

/* Reads four hex digits and advances the pointer. */
static unsigned hex4(const char **p) {
    unsigned n = 0;
    for (int i = 0; i < 4; i++) {
        unsigned char c = (unsigned char)**p;
        if (!isxdigit(c)) fail("Invalid Unicode escape sequence in prefs.js.");
        (*p)++; n = n * 16 + (unsigned)(isdigit(c) ? c - '0' : tolower(c) - 'a' + 10);
    }
    return n;
}

char *json_string(const char **p) {
    if (*(*p)++ != '"') fail("Invalid string in prefs.js.");
    Buf b = {0};
    while (**p && **p != '"') {
        unsigned char c = (unsigned char)*(*p)++;
        if (c != '\\') { appendn(&b, &c, 1); continue; }
        char e = *(*p)++;
        switch (e) {
        case '"': case '\\': case '/': appendn(&b, &e, 1); break;
        case 'n': append(&b, "\n"); break;
        case 'r': append(&b, "\r"); break;
        case 't': append(&b, "\t"); break;
        case 'b': append(&b, "\b"); break;
        case 'f': append(&b, "\f"); break;
        case 'u': {
            unsigned u = hex4(p);
            if (u >= 0xd800 && u <= 0xdbff) {
                if (strncmp(*p, "\\u", 2)) fail("Missing Unicode surrogate in prefs.js.");
                *p += 2; unsigned low = hex4(p);
                if (low < 0xdc00 || low > 0xdfff) fail("Invalid Unicode surrogate in prefs.js.");
                u = 0x10000 + (u - 0xd800) * 1024 + low - 0xdc00;
            }
            utf8(&b, u); break;
        }
        default: fail("Invalid escape sequence in prefs.js.");
        }
    }
    if (**p != '"') fail("Unterminated string in prefs.js.");
    (*p)++; return take(&b);
}
