/* Find the default Thunderbird profile. */
#include "account/profile.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "base/error.h"
#include "base/file.h"
#include "base/memory.h"
#include "base/text.h"

/* Finds the folder containing profiles.ini. */
static char *thunderbird_root(const char *home) {
    static const char *places[] = {
        ".thunderbird", "snap/thunderbird/common/.thunderbird",
        ".var/app/org.mozilla.Thunderbird/.thunderbird", ".var/app/org.mozilla.thunderbird/.thunderbird"
    };
    for (size_t i = 0; i < sizeof places / sizeof *places; i++) {
        char *root = path_join(home, places[i]), *ini = path_join(root, "profiles.ini");
        bool found = !access(ini, R_OK);
        free(ini);
        if (found) return root;
        free(root);
    }
    fail("Thunderbird profile not found. Start Thunderbird once.");
}

char *find_profile(const char *home) {
    char *root = thunderbird_root(home), *ini = path_join(root, "profiles.ini");
    char *data = read_file(ini), *save = NULL, *found = NULL, *candidate = NULL;
    bool install = false;
    for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        line = trim(line);
        if (*line == '[') { install = !strncmp(line, "[Install", 8); continue; }
        if (install && !strncmp(line, "Default=", 8)) { free(found); found = copy(line + 8); break; }
        if (!strncmp(line, "Path=", 5)) { free(candidate); candidate = copy(line + 5); }
        if (!strcmp(line, "Default=1") && candidate) { free(found); found = copy(candidate); }
    }
    if (!found) fail("No default Thunderbird profile found.");
    char *result = found[0] == '/' ? copy(found) : path_join(root, found);
    free(root); free(ini); free(data); free(found); free(candidate); return result;
}
