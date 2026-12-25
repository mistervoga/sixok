/* Read headers. */
#include "mime/header.h"

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "base/buffer.h"
#include "base/memory.h"
#include "base/text.h"

char *header_value(const char *headers, const char *name) {
    Buf out = {0}; size_t namelen = strlen(name); bool found = false;
    const char *p = headers;
    while (*p) {
        const char *end = strchr(p, '\n'); if (!end) end = p + strlen(p);
        size_t n = (size_t)(end - p); if (n && p[n - 1] == '\r') n--;
        if (!n) break;
        if ((*p == ' ' || *p == '\t') && found) {
            char *line = slice(p, n); append(&out, " "); append(&out, trim(line)); free(line);
        } else {
            if (found) break;
            if (n > namelen && !strncasecmp(p, name, namelen) && p[namelen] == ':') {
                char *line = slice(p + namelen + 1, n - namelen - 1);
                append(&out, trim(line)); free(line); found = true;
            }
        }
        p = *end ? end + 1 : end;
    }
    return take(&out);
}

