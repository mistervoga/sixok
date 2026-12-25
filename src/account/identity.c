/* Sender, signature and servers of a Thunderbird account. */
#include "account/identity.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "account/accounts.h"
#include "account/prefs.h"
#include "base/buffer.h"
#include "base/error.h"
#include "base/file.h"
#include "base/memory.h"
#include "base/text.h"

/* Returns the port, or the default if none is stored. */
static int port_or(int port, int standard) { return port > 0 ? port : standard; }

/* Copies the value, or the default if the value is empty. */
static char *copy_or(const char *value, const char *standard) { return copy(*value ? value : standard); }

Identity identity_from(Pref *prefs, const char *email) {
    char *prefix = find_identity(prefs, email);
    Identity id = {.email = copy(pref(prefs, prefix, "useremail"))};
    id.name = copy(pref(prefs, prefix, "fullName"));
    id.signature = copy(pref(prefs, prefix, "htmlSigText"));
    id.key = copy(pref(prefs, prefix, "openpgp_key_id"));
    id.html = !strcmp(pref(prefs, prefix, "htmlSigFormat"), "true");
    id.separator = strcmp(pref(prefs, prefix, "suppress_signature_separator"), "true") != 0;
    if (!strcmp(pref(prefs, prefix, "attach_signature"), "true")) {
        const char *path = pref(prefs, prefix, "sig_file");
        free(id.signature); id.signature = read_file(path);
        const char *ext = strrchr(path, '.');
        id.html = ext && (!strcasecmp(ext, ".html") || !strcasecmp(ext, ".htm"));
    }
    const char *server = pref(prefs, prefix, "smtpServer");
    if (!*server) server = pref(prefs, "mail.smtp.", "defaultserver");
    Buf smtp = {0}; printbuf(&smtp, "mail.smtpserver.%s.", server);
    id.host = copy(pref(prefs, smtp.s, "hostname"));
    id.user = copy_or(pref(prefs, smtp.s, "username"), id.email);
    id.port = atoi(pref(prefs, smtp.s, "port"));
    id.tls = atoi(pref(prefs, smtp.s, "try_ssl"));
    /* Find the IMAP server through the Thunderbird account of this identity. */
    const char *identity_id = prefix + strlen("mail.identity.");
    size_t identity_len = strlen(identity_id) - 1;
    for (Pref *p = prefs; p; p = p->next) {
        size_t len = strlen(p->key);
        if (strncmp(p->key, "mail.account.", 13) || len < 11 || strcmp(p->key + len - 11, ".identities")) continue;
        char *values = copy(p->value), *save = NULL;
        bool matches = false;
        for (char *v = strtok_r(values, ",", &save); v; v = strtok_r(NULL, ",", &save))
            if (strlen(trim(v)) == identity_len && !strncmp(trim(v), identity_id, identity_len)) matches = true;
        free(values);
        if (!matches) continue;
        Buf account = {0}, incoming = {0};
        appendn(&account, p->key, len - 10);
        printbuf(&incoming, "mail.server.%s.", pref(prefs, account.s, "server"));
        if (strcmp(pref(prefs, incoming.s, "type"), "imap")) { free(account.s); free(incoming.s); break; }
        id.imap_host = copy(pref(prefs, incoming.s, "hostname"));
        id.imap_user = copy_or(pref(prefs, incoming.s, "userName"), id.email);
        id.imap_port = atoi(pref(prefs, incoming.s, "port"));
        id.imap_tls = atoi(pref(prefs, incoming.s, "socketType"));
        free(account.s); free(incoming.s); break;
    }
    if (!id.imap_host) { id.imap_host = copy(""); id.imap_user = copy(""); }
    free(prefix); free(smtp.s);
    /* Thunderbird does not always store default ports. */
    id.port = port_or(id.port, id.tls == 3 ? 465 : 587);
    id.imap_port = port_or(id.imap_port, id.imap_tls == 3 ? 993 : 143);
    return id;
}

void free_identity(Identity *id) {
    free(id->email); free(id->name); free(id->signature); free(id->key); free(id->host); free(id->user);
    free(id->imap_host); free(id->imap_user);
}
