/* Growing buffer that is always NUL-terminated. */
#include "base/buffer.h"

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/error.h"
#include "base/memory.h"

void appendn(Buf *b, const void *s, size_t n) {
    if (n > SIZE_MAX - b->len - 1) fail("Input too large.");
    size_t need = b->len + n + 1;
    if (need > b->cap) {
        size_t cap = b->cap ? b->cap : 256;
        while (cap < need) {
            if (cap > SIZE_MAX / 2) { cap = need; break; }
            cap *= 2;
        }
        char *p = realloc(b->s, cap);
        if (!p) fail("Out of memory.");
        b->s = p; b->cap = cap;
    }
    if (n) memcpy(b->s + b->len, s, n);
    b->len += n; b->s[b->len] = '\0';
}

void append(Buf *b, const char *s) { appendn(b, s, strlen(s)); }

void printbuf(Buf *b, const char *fmt, ...) {
    va_list ap; char *s = NULL;
    va_start(ap, fmt); int n = vasprintf(&s, fmt, ap); va_end(ap);
    if (n < 0) fail("Out of memory.");
    appendn(b, s, (size_t)n); free(s);
}

char *take(Buf *b) {
    char *p = b->s ? b->s : copy("");
    *b = (Buf){0}; return p;
}

char *slice(const char *s, size_t n) { Buf b = {0}; appendn(&b, s, n); return take(&b); }
