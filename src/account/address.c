/* Validate mail addresses and collect recipients. */
#include "account/address.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "base/buffer.h"
#include "base/error.h"
#include "base/memory.h"
#include "base/text.h"

bool valid_address(const char *s) {
    const char *at = strchr(s, '@');
    if (!at || at == s || !at[1] || strchr(at + 1, '@') || strlen(s) > 254) return false;
    for (const char *p = s; p < at; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || strchr(".!#$%&'*+-/=?^_`{|}~", *p))) return false;
    for (const char *p = at + 1; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '.' || *p == '-')) return false;
    return true;
}

bool valid_recipients(const char *value) {
    char *list = copy(value), *save = NULL; size_t count = 0; bool valid = true;
    for (char *p = strtok_r(list, ",", &save); p; p = strtok_r(NULL, ",", &save), count++)
        if (!valid_address(trim(p))) valid = false;
    free(list); return valid && count;
}

void add_recipients(Buf *to, const char *value) {
    if (!valid_recipients(value)) fail("Invalid mail address: %s", value);
    char *list = copy(value), *save = NULL;
    for (char *p = strtok_r(list, ",", &save); p; p = strtok_r(NULL, ",", &save)) {
        if (to->len) append(to, ", ");
        append(to, trim(p));
    }
    free(list);
}
