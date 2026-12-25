/* Run curl; credentials are only passed through anonymous memory. */
#include "net/curl.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "base/buffer.h"
#include "base/error.h"
#include "base/file.h"
#include "config.h"

/* Translates a curl status into a message. */
static const char *curl_error(int code) {
    switch (code) {
    case 6: case 7: return "Cannot reach the mail server";
    case 28: return "The mail server timed out";
    case 35: return "TLS connection failed";
    case 55: return "The mail server rejected the message";
    case 60: return "The mail server certificate is invalid";
    case 127: return "curl is not installed";
    default: return "The mail server request failed";
    }
}

Buf curl_run(Buf *config, const char *upload) {
    int config_fd = memfd_create("sixok-config", 0);
    int input_fd = upload ? memfd_create("sixok-message", MFD_CLOEXEC) : open("/dev/null", O_RDONLY | O_CLOEXEC);
    int output[2];
    if (config_fd < 0 || input_fd < 0 || pipe2(output, O_CLOEXEC)) fail("Cannot prepare transfer: %s", strerror(errno));
    write_all(config_fd, config->s, config->len);
    explicit_bzero(config->s, config->len); free(config->s); *config = (Buf){0};
    if (upload) { write_all(input_fd, upload, strlen(upload)); if (lseek(input_fd, 0, SEEK_SET) < 0) fail("Cannot read message: %s", strerror(errno)); }
    if (lseek(config_fd, 0, SEEK_SET) < 0) fail("Cannot read transfer settings: %s", strerror(errno));
    char fd_path[64]; snprintf(fd_path, sizeof fd_path, "/proc/self/fd/%d", config_fd);
    pid_t parent_pid = getpid();
    pid_t pid = fork();
    if (pid < 0) fail("Cannot start curl: %s", strerror(errno));
    if (!pid) {
        if (prctl(PR_SET_PDEATHSIG, SIGTERM) || getppid() != parent_pid) _exit(126);
        if (dup2(input_fd, STDIN_FILENO) < 0 || dup2(output[1], STDOUT_FILENO) < 0) _exit(126);
        close(input_fd); close(output[0]); close(output[1]);
        if (upload) execlp("curl", "curl", "--disable", "--config", fd_path, "--upload-file", "-", (char *)NULL);
        else execlp("curl", "curl", "--disable", "--config", fd_path, (char *)NULL);
        _exit(127);
    }
    close(config_fd); close(input_fd); close(output[1]);
    Buf response = {0}; char block[8192]; ssize_t n; int read_error = 0;
    while ((n = read(output[0], block, sizeof block)) != 0) {
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 || response.len + (size_t)n > INPUT_LIMIT) { read_error = 1; kill(pid, SIGTERM); break; }
        appendn(&response, block, (size_t)n);
    }
    close(output[0]); int status = 0; pid_t waited;
    do { waited = waitpid(pid, &status, 0); } while (waited < 0 && errno == EINTR);
    if (waited < 0) fail("Cannot wait for curl: %s", strerror(errno));
    if (read_error) fail("The server response is unreadable or exceeds 16 MiB.");
    int code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    if (code == 67) {
        fputs("sixok: Login rejected. Set a new password: sixok account password\n", stderr);
        exit(EXIT_LOGIN);
    }
    if (code) fail("%s (curl status %d).", curl_error(code), code);
    if (!response.s) append(&response, "");
    return response;
}

void curl_setting(Buf *b, const char *key, const char *value) {
    printbuf(b, "%s = \"", key);
    for (const char *p = value; *p; p++) {
        if ((unsigned char)*p < 32 || (unsigned char)*p == 127) fail("Transfer settings contain control characters.");
        if (*p == '"' || *p == '\\') append(b, "\\");
        appendn(b, p, 1);
    }
    append(b, "\"\n");
}

void curl_login(Buf *config, const char *user, const char *password) {
    /* curl splits user and password at the first colon. */
    if (!*user || strchr(user, ':')) fail("Invalid user name in Thunderbird.");
    Buf login = {0}; printbuf(&login, "%s:%s", user, password);
    curl_setting(config, "user", login.s);
    explicit_bzero(login.s, login.len); free(login.s);
}

void curl_defaults(Buf *config) {
    /* Give up after 60 s without progress instead of a fixed total time: large attachments may
 * take long. */
    append(config, "ssl-reqd\ngloboff\nsilent\nshow-error\nfail-early\nproto = \"=imap,imaps,smtp,smtps\"\n"
                   "connect-timeout = 15\nspeed-limit = 1\nspeed-time = 60\n");
}
