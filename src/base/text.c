/* Small text helpers: paths, whitespace, numeric options. */
#include "base/text.h"

#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "base/buffer.h"
#include "base/error.h"

char *path_join(const char *a, const char *b) {
    Buf r = {0}; printbuf(&r, "%s/%s", a, b); return take(&r);
}

char *trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

unsigned long long number_option(const char *text, const char *name, unsigned long long maximum) {
    if (!*text || strspn(text, "0123456789") != strlen(text)) fail("%s: expected a number from 1 to %llu.", name, maximum);
    char *end = NULL; errno = 0; unsigned long long n = strtoull(text, &end, 10);
    if (errno || *end || !n || n > maximum) fail("%s: expected a number from 1 to %llu.", name, maximum);
    return n;
}
