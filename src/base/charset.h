/* Convert character sets to UTF-8. */
#ifndef SIXOK_BASE_CHARSET_H
#define SIXOK_BASE_CHARSET_H

#include <stddef.h>

/* Converts n bytes to UTF-8, replacing invalid input (caller frees). */
char *to_utf8(const char *s, size_t n, const char *charset);

#endif
