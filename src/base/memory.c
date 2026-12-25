/* Allocate memory; exits when out of memory. */
#include "base/memory.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "base/error.h"

void *alloc(size_t n) {
    void *p = calloc(n ? n : 1, 1);
    if (!p) fail("Out of memory.");
    return p;
}

char *copy(const char *s) {
    char *p = strdup(s);
    if (!p) fail("Out of memory.");
    return p;
}
