/* Normalize line endings to CRLF. */
#include "mime/canonical.h"

#include "base/buffer.h"

char *canonical(const char *s) {
    Buf b = {0};
    for (; *s; s++) {
        if (*s == '\r') { append(&b, "\r\n"); if (s[1] == '\n') s++; }
        else if (*s == '\n') append(&b, "\r\n");
        else appendn(&b, s, 1);
    }
    return take(&b);
}
