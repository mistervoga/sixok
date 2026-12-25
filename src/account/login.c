/* Load the password; ask for, verify and store it on first use. */
#include "account/login.h"

#include <errno.h>
#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "account/password.h"
#include "base/ask.h"
#include "base/error.h"
#include "base/memory.h"
#include "net/curl.h"
#include "net/imap.h"
#include "pgp/gpg.h"
#include "pgp/key.h"

/* Gmail requires app passwords and gets its own hints. */
static bool is_gmail(const Identity *id) { return !strcasecmp(id->imap_host, "imap.gmail.com"); }

/* Removes spaces in place. */
static void remove_spaces(char *s) {
    /* Google displays app passwords in groups of four. */
    char *out = s;
    for (; *s; s++) if (*s != ' ') *out++ = *s;
    *out = '\0';
}

/* Explains app passwords and offers to open the Google page. */
static void open_app_passwords(void) {
    const char *url = "https://myaccount.google.com/apppasswords";
    fprintf(stderr, "Gmail requires an app password (needs 2FA)\n%s\n", url);
    if (!ask_yes("Open the page in your browser?")) return;
    gchar *command[] = {(gchar *)"xdg-open", (gchar *)url, NULL};
    if (!g_spawn_async(NULL, command, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL))
        fputs("xdg-open is not available.\n", stderr);
}

/* Tests the password on the IMAP server. Returns false only if the login is rejected; other
 * errors exit. */
static bool accepted(const Identity *id, const char *password) {
    /* Runs in a child process because an error exits the program. */
    if (!*id->imap_host) return true;
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) fail("Cannot start process: %s", strerror(errno));
    if (!pid) { Buf response = imap_request(id, password, false, "NOOP"); free(response.s); _exit(0); }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) if (errno != EINTR) fail("waitpid: %s", strerror(errno));
    if (WIFEXITED(status) && WEXITSTATUS(status) == EXIT_LOGIN) return false;
    if (!WIFEXITED(status) || WEXITSTATUS(status)) exit(EXIT_FAILURE); /* The child already printed the message. */
    return true;
}

/* Imports the user's private key from a Thunderbird backup into GnuPG. */
static void import_own_key(gpgme_ctx_t ctx, const Identity *id) {
    fprintf(stderr, "Private key %s is missing from GnuPG.\n"
            "Export it in Thunderbird: Tools, OpenPGP Key Manager, File, Backup Secret Key(s) To File.\n", id->key);
    char *path = ask("Path to the file: ");
    if (!path || !*path) fail("Cancelled.");
    gpgme_data_t data;
    gcheck(gpgme_data_new_from_file(&data, path, 1), "Cannot read key file");
    gpgme_error_t err = gpgme_op_import(ctx, data);
    gpgme_data_release(data); free(path); gcheck(err, "Cannot import key");
}

/* Asks without echo until the server accepts the password. */
static char *ask_password(const Identity *id) {
    bool gmail = is_gmail(id);
    fprintf(stderr, "Account: %s\n", id->email);
    if (gmail) open_app_passwords();
    for (;;) {
        char *entered = getpass(gmail ? "App password (hidden): " : "Password (hidden): ");
        if (!entered || !*entered) fail("Cancelled.");
        if (gmail) remove_spaces(entered);
        if (gmail && strlen(entered) != 16) fputs("Invalid app password: 16 characters expected.\n", stderr);
        else if (!valid_password(entered)) fputs("Invalid password.\n", stderr);
        else if (accepted(id, entered)) {
            char *password = copy(entered);
            explicit_bzero(entered, strlen(entered)); return password;
        }
        fputs("Try again (Enter = cancel).\n", stderr);
    }
}

/* Returns a key to encrypt the password with: the one of the account, otherwise one of another
 * Thunderbird account. This makes accounts without a key usable. */
static gpgme_key_t storage_key(gpgme_ctx_t ctx, const Identity *id, Pref *prefs) {
    gpgme_key_t key = find_secret_key(ctx, id->key);
    if (!key && *id->key) {
        import_own_key(ctx, id); key = find_secret_key(ctx, id->key);
        if (!key) fail("Key %s is still missing from GnuPG or has expired.", id->key);
    }
    for (Pref *p = prefs; p && !key; p = p->next) {
        const char *end = strrchr(p->key, '.');
        if (!strncmp(p->key, "mail.identity.", 14) && end && !strcmp(end, ".openpgp_key_id")) key = find_secret_key(ctx, p->value);
    }
    if (!key) fail("No OpenPGP key found. Create one in Thunderbird: Account Settings, End-To-End Encryption.");
    if (!usable_encryption_key(key)) fail("Key %s cannot encrypt.", key->subkeys->fpr);
    return key;
}

char *login(gpgme_ctx_t ctx, const Identity *id, Pref *prefs, const char *home, bool renew) {
    bool terminal = isatty(STDIN_FILENO);
    char *path = password_path(home, id->email), *password = NULL;
    bool stored = !access(path, R_OK);
    if (stored && !renew) {
        password = decrypt_password(ctx, path);
        /* In a terminal, verify before the user writes so that no text is lost. */
        if (!terminal || accepted(id, password)) { free(path); return password; }
        explicit_bzero(password, strlen(password)); free(password);
    }
    free(path);
    if (!terminal) fail("No password stored for %s. Run this once in a terminal: sixok account password", id->email);
    gpgme_key_t key = storage_key(ctx, id, prefs);
    password = ask_password(id);
    save_password(ctx, key, home, id->email, password);
    fputs("Password encrypted and stored.\n", stderr);
    gpgme_key_unref(key); return password;
}
