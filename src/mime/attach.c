/* Attach files to outgoing messages. */
#include "mime/attach.h"

#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "base/base64.h"
#include "base/buffer.h"
#include "base/error.h"
#include "base/memory.h"
#include "base/random.h"
#include "config.h"

void add_attachment(Attachment **files, const char *path) {
    Attachment *item = alloc(sizeof *item); item->path = copy(path);
    while (*files) files = &(*files)->next;
    *files = item;
}

char *with_attachments(const char *body, Attachment *files) {
    if (!files) return copy(body);
    char boundary[33]; random_hex(boundary); Buf out = {0};
    printbuf(&out, "Content-Type: multipart/mixed; boundary=\"mixed-%s\"\r\n\r\n--mixed-%s\r\n%s", boundary, boundary, body);
    size_t total = strlen(body);
    for (Attachment *file = files; file; file = file->next) {
        int fd = open(file->path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) fail("Attachment %s: %s", file->path, strerror(errno));
        struct stat st;
        if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size < 0 || (uintmax_t)st.st_size > INPUT_LIMIT) fail("Attachment is not a regular file or exceeds 16 MiB: %s", file->path);
        Buf bytes = {0}; char block[8192]; ssize_t n;
        while ((n = read(fd, block, sizeof block)) != 0) {
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) fail("Cannot read attachment: %s", strerror(errno));
            if (total + bytes.len + (size_t)n > INPUT_LIMIT) fail("The message with attachments exceeds 16 MiB.");
            appendn(&bytes, block, (size_t)n);
        }
        close(fd); total += bytes.len;
        const char *base = strrchr(file->path, '/'); base = base ? base + 1 : file->path;
        gchar *name = g_uri_escape_string(base, NULL, false);
        printbuf(&out, "\r\n--mixed-%s\r\nContent-Type: application/octet-stream\r\nContent-Disposition: attachment; filename*=UTF-8''%s\r\nContent-Transfer-Encoding: base64\r\n\r\n", boundary, name);
        base64(&out, (unsigned char *)bytes.s, bytes.len, true);
        free(bytes.s); g_free(name);
    }
    printbuf(&out, "\r\n--mixed-%s--\r\n", boundary); return take(&out);
}

void free_attachments(Attachment *files) {
    while (files) { Attachment *next = files->next; free(files->path); free(files); files = next; }
}
