/* Ask for missing message details in the terminal. */
#include "mail/compose.h"

#include <errno.h>
#include <glib.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "account/address.h"
#include "base/ask.h"
#include "base/buffer.h"
#include "base/error.h"
#include "base/file.h"
#include "base/text.h"
#include "config.h"

void ask_missing(MailOptions *o) {
    while (!o->to.len) {
        char *address = ask("Recipient address (separate several with commas): ");
        if (!address) fail("Cancelled. Nothing was sent.");
        if (valid_recipients(address)) add_recipients(&o->to, address);
        else fputs("Invalid address. Format: name@example.org\n", stderr);
        free(address);
    }
    if (o->subject) return;
    o->typed_subject = ask("Subject: ");
    if (!o->typed_subject) fail("Cancelled. Nothing was sent.");
    o->subject = o->typed_subject;
}

/* Reads the message line by line in the terminal until Ctrl+D (caller frees). */
static char *type_text(void) {
    fputs("Message, finish with Ctrl+D on an empty line:\n", stderr);
    Buf text = {0}; char *line = NULL; size_t size = 0; ssize_t n;
    while ((n = getline(&line, &size, stdin)) >= 0) {
        if (memchr(line, '\0', (size_t)n)) fail("Text input contains a NUL byte.");
        if (text.len + (size_t)n > INPUT_LIMIT) fail("Input exceeds 16 MiB.");
        appendn(&text, line, (size_t)n);
    }
    if (ferror(stdin)) fail("Read error.");
    clearerr(stdin); /* The confirmation prompt still follows after EOF. */
    free(line); return take(&text);
}

/* Runs the editor on path and waits. Returns false if it exits with an error. */
static bool run_editor(const char *editor, const char *path) {
    fflush(NULL);
    signal(SIGINT, SIG_IGN); /* Ctrl+C belongs to the editor. */
    pid_t pid = fork();
    if (pid < 0) fail("Cannot start editor: %s", strerror(errno));
    if (!pid) {
        signal(SIGINT, SIG_DFL);
        if (editor) execl("/bin/sh", "sh", "-c", "exec $0 \"$1\"", editor, path, (char *)NULL);
        /* Vim must not leave copies of the text; the status line explains how to finish. */
        else execlp("vim", "vim", "-n", "-i", "NONE", "-c", "set noundofile nobackup nowritebackup filetype=mail laststatus=2",
                    "-c", "set statusline=Send:\\ Esc\\ :wq\\ Enter\\ \\ \\ Cancel:\\ Esc\\ :cq\\ Enter", "-c", "startinsert", path, (char *)NULL);
        _exit(127);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) if (errno != EINTR) fail("waitpid: %s", strerror(errno));
    signal(SIGINT, SIG_DFL);
    return WIFEXITED(status) && !WEXITSTATUS(status);
}

char *write_text(void) {
    const char *editor = getenv("VISUAL");
    if (!editor || !*editor) editor = getenv("EDITOR");
    if (editor && !*editor) editor = NULL;
    gchar *vim = g_find_program_in_path("vim"); bool usable = editor || vim;
    g_free(vim);
    if (!usable) return type_text();
    const char *folder = getenv("XDG_RUNTIME_DIR"); /* Kept in memory and readable only by the user. */
    char *path = path_join(folder && *folder ? folder : "/tmp", "sixok-XXXXXX");
    int fd = mkstemp(path);
    if (fd < 0) fail("%s: %s", path, strerror(errno));
    close(fd);
    bool finished = run_editor(editor, path);
    FILE *file = finished ? fopen(path, "r") : NULL;
    unlink(path); free(path);
    if (!file) fail("Cancelled. Nothing was sent.");
    char *text = read_stream(file); fclose(file); return text;
}
