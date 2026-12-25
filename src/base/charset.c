/* Convert character sets to UTF-8. */
#include "base/charset.h"

#include <glib.h>
#include <stddef.h>
#include <strings.h>

#include "base/memory.h"

char *to_utf8(const char *s, size_t n, const char *charset) {
    gchar *converted = NULL;
    if (*charset && strcasecmp(charset, "utf-8") && strcasecmp(charset, "us-ascii"))
        converted = g_convert(s, (gssize)n, "UTF-8", charset, NULL, NULL, NULL);
    if (!converted) converted = g_utf8_make_valid(s, (gssize)n);
    char *out = copy(converted); g_free(converted); return out;
}
