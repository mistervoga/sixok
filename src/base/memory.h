/* Allocate memory; exits when out of memory. */
#ifndef SIXOK_BASE_MEMORY_H
#define SIXOK_BASE_MEMORY_H

#include <stddef.h>

/* Like calloc: zeroed memory (caller frees). */
void *alloc(size_t n);

/* Like strdup (caller frees). */
char *copy(const char *s);

#endif
