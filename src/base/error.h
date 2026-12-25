/* Report an error and exit. */
#ifndef SIXOK_BASE_ERROR_H
#define SIXOK_BASE_ERROR_H

/* Prints "sixok: message" to stderr and exits with status 1. */
void fail(const char *fmt, ...) __attribute__((format(printf, 1, 2), noreturn));

#endif
