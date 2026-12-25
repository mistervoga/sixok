/* Growing buffer that is always NUL-terminated. */
#ifndef SIXOK_BASE_BUFFER_H
#define SIXOK_BASE_BUFFER_H

#include <stddef.h>
#include <stdio.h>

typedef struct { char *s; size_t len, cap; } Buf;

/* Appends n bytes. */
void appendn(Buf *b, const void *s, size_t n);

/* Appends a string. */
void append(Buf *b, const char *s);

/* Appends formatted text like printf. */
void printbuf(Buf *b, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

/* Hands the content to the caller (caller frees) and empties the buffer. Never NULL. */
char *take(Buf *b);

/* Copies n bytes as a string (caller frees). */
char *slice(const char *s, size_t n);

#endif
