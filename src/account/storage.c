/* Files kept in ~/.config/sixok. */
#include "account/storage.h"

#include <errno.h>
#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "base/error.h"
#include "base/file.h"
#include "base/text.h"

char *storage_path(const char *home, const char *name) {
    char *dir = path_join(home, ".config/sixok"), *path = path_join(dir, name);
    free(dir); return path;
}

void storage_save(const char *home, const char *name, const char *text) {
    char *dir = path_join(home, ".config/sixok"), *path = path_join(dir, name);
    if (g_mkdir_with_parents(dir, 0700) || chmod(dir, 0700)) fail("%s: %s", dir, strerror(errno));
    char *temporary = path_join(dir, ".new-XXXXXX");
    int fd = mkstemp(temporary);
    if (fd < 0) fail("%s: %s", dir, strerror(errno));
    write_all(fd, text, strlen(text));
    if (close(fd) || rename(temporary, path)) { unlink(temporary); fail("%s: %s", path, strerror(errno)); }
    free(dir); free(path); free(temporary);
}
