/* Read and write files and streams. */
#ifndef SIXOK_BASE_FILE_H
#define SIXOK_BASE_FILE_H

#include <stddef.h>
#include <stdio.h>

/* Reads text until EOF, at most 16 MiB and without NUL bytes (caller frees). */
char *read_stream(FILE *f);

/* Reads a text file (caller frees). */
char *read_file(const char *path);

/* Writes all n bytes or exits. */
void write_all(int fd, const void *buffer, size_t n);

#endif
