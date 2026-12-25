/* Read and write files and streams. */
#include "base/file.h"

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "base/buffer.h"
#include "base/error.h"
#include "config.h"

char *read_stream(FILE *f) {
    Buf b = {0}; char block[8192]; size_t n;
    while ((n = fread(block, 1, sizeof block, f))) {
        if (b.len + n > INPUT_LIMIT) fail("Input exceeds 16 MiB.");
        if (memchr(block, '\0', n)) fail("Text input contains a NUL byte.");
        appendn(&b, block, n);
    }
    if (ferror(f)) fail("Read error: %s", strerror(errno));
    return take(&b);
}

char *read_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) fail("%s: %s", path, strerror(errno));
    char *s = read_stream(f); fclose(f); return s;
}

void write_all(int fd, const void *buffer, size_t n) {
    const char *p = buffer;
    while (n) {
        ssize_t w = write(fd, p, n);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) fail("Write error: %s", strerror(errno));
        p += w; n -= (size_t)w;
    }
}
