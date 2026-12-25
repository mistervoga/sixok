/* Mail settings from the Thunderbird prefs.js. */
#include "account/prefs.h"

#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "account/json.h"
#include "base/buffer.h"
#include "base/error.h"
#include "base/file.h"
#include "base/memory.h"
#include "base/text.h"

Pref *read_prefs(const char *profile) {
    char *path = path_join(profile, "prefs.js"), *data = read_file(path), *save = NULL;
    Pref *prefs = NULL, **last = &prefs;
    for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        if (strncmp(line, "user_pref(\"mail.", 16)) continue;
        const char *p = line + 10;
        char *key = json_string(&p);
        while (isspace((unsigned char)*p)) p++;
        if (*p++ != ',') fail("Invalid preference in prefs.js.");
        while (isspace((unsigned char)*p)) p++;
        char *value;
        if (*p == '"') value = json_string(&p);
        else {
            const char *end = strchr(p, ')');
            if (!end) fail("Invalid preference in prefs.js.");
            Buf b = {0}; appendn(&b, p, (size_t)(end - p)); value = take(&b);
            char *v = copy(trim(value)); free(value); value = v;
        }
        Pref *item = alloc(sizeof *item);
        *item = (Pref){key, value, NULL}; *last = item; last = &item->next;
    }
    free(data); free(path); return prefs;
}

const char *pref(Pref *p, const char *prefix, const char *name) {
    size_t n = strlen(prefix);
    for (; p; p = p->next)
        if (!strncmp(p->key, prefix, n) && !strcmp(p->key + n, name)) return p->value;
    return "";
}

void free_prefs(Pref *prefs) {
    while (prefs) { Pref *next = prefs->next; free(prefs->key); free(prefs->value); free(prefs); prefs = next; }
}
