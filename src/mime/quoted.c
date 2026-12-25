/* Decode quoted-printable. */
#include "mime/quoted.h"

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>

#include "base/buffer.h"

Buf decode_qp(const char *s, bool word) {
    Buf out = {0};
    for (size_t i = 0; s[i]; i++) {
        if (s[i] == '=' && s[i + 1] == '\n') { i++; continue; }
        if (s[i] == '=' && s[i + 1] == '\r' && s[i + 2] == '\n') { i += 2; continue; }
        if (s[i] == '=' && s[i + 1] && s[i + 2] && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) {
            unsigned char hi = (unsigned char)s[i + 1], lo = (unsigned char)s[i + 2];
            unsigned char c = (unsigned char)((isdigit(hi) ? hi - '0' : tolower(hi) - 'a' + 10) * 16 + (isdigit(lo) ? lo - '0' : tolower(lo) - 'a' + 10));
            appendn(&out, &c, 1); i += 2;
        } else if (word && s[i] == '_') append(&out, " ");
        else appendn(&out, s + i, 1);
    }
    return out;
}
