/* Report an error and exit. */
#include "base/error.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void fail(const char *fmt, ...) {
    va_list ap; char *message = NULL;
    va_start(ap, fmt); int n = vasprintf(&message, fmt, ap); va_end(ap);
    if (n < 0) { fputs("sixok: out of memory\n", stderr); exit(EXIT_FAILURE); }
    fputs("sixok: ", stderr);
    fputs(message, stderr); fputc('\n', stderr); free(message);
    exit(EXIT_FAILURE);
}
