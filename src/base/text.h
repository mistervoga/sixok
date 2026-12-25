/* Small text helpers: paths, whitespace, numeric options. */
#ifndef SIXOK_BASE_TEXT_H
#define SIXOK_BASE_TEXT_H

/* Joins two path components with "/" (caller frees). */
char *path_join(const char *a, const char *b);

/* Trims whitespace at both ends in place and returns the new start. */
char *trim(char *s);

/* Parses a number from 1 to maximum; name appears in the error message. */
unsigned long long number_option(const char *text, const char *name, unsigned long long maximum);

#endif
