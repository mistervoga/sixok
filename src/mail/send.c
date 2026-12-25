/* Compose, sign and send a message. */
#include "mail/send.h"

#include <ctype.h>
#include <libxml/tree.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "base/ask.h"
#include "base/error.h"
#include "base/file.h"
#include "config.h"
#include "mail/compose.h"
#include "mime/attach.h"
#include "mime/body.h"
#include "mime/envelope.h"
#include "net/smtp.h"
#include "pgp/encrypt.h"
#include "pgp/key.h"
#include "pgp/sign.h"

/* Reads the message text and checks that it is valid, non-empty UTF-8 (caller frees). */
static char *read_text(bool terminal) {
    char *text = terminal ? write_text() : read_stream(stdin);
    size_t n = strlen(text);
    while (n && isspace((unsigned char)text[n - 1])) text[--n] = '\0';
    if (!n) fail("The message is empty.");
    if (!xmlCheckUTF8(BAD_CAST text)) fail("The message must be UTF-8.");
    return text;
}

/* Returns the signing key of the account. NULL means the user agreed to send unsigned. */
static gpgme_key_t own_key(gpgme_ctx_t ctx, const Identity *id, bool terminal, bool encrypt) {
    gpgme_key_t key = find_secret_key(ctx, id->key);
    if (key) return key;
    if (*id->key) fail("Private key %s is missing from GnuPG or has expired. Set it up: sixok account password", id->key);
    if (encrypt || !terminal) fail("%s has no OpenPGP key in Thunderbird (Account Settings, End-To-End Encryption).", id->email);
    fprintf(stderr, "%s has no OpenPGP key.\n", id->email);
    if (!ask_yes("Send without a signature?")) fail("Cancelled. Nothing was sent.");
    return NULL;
}

void mail_send(gpgme_ctx_t ctx, const Identity *id, const char *password, MailOptions *o) {
    bool terminal = isatty(STDIN_FILENO);
    if (terminal) { fprintf(stderr, "From: %s\n", id->email); ask_missing(o); }
    if (!xmlCheckUTF8(BAD_CAST o->subject)) fail("The subject must be UTF-8.");
    /* Check everything that can fail before the user starts writing. */
    gpgme_key_t key = own_key(ctx, id, terminal, o->encrypt);
    gpgme_key_t *keys = o->encrypt ? encryption_keys(ctx, key, id->email, o->to.s) : NULL;
    free(with_attachments("", o->files));

    char *text = read_text(terminal), *plain = NULL;
    char *text_body = mime_body(text, id, &plain), *body = with_attachments(text_body, o->files);
    free(text); free(plain); free(text_body);
    if (terminal) {
        fprintf(stderr, "\nTo:      %s\nSubject: %s\n", o->to.s, o->subject);
        if (!ask_yes("Send this message now?")) fail("Cancelled. Nothing was sent.");
    }

    char *mail = key ? signed_mail(ctx, key, id, body, o->subject, o->to.s) : plain_envelope(id, body, o->subject, o->to.s);
    if (o->encrypt) { char *encrypted = encrypt_mail(ctx, keys, mail); free(mail); mail = encrypted; }
    if (strlen(mail) > INPUT_LIMIT) fail("The message exceeds 16 MiB.");
    send_mail(id, o->to.s, mail, password);
    printf("Sent to %s (%s)\n", o->to.s, !key ? "unsigned" : o->encrypt ? "signed, encrypted" : "signed");
    free(body); free(mail); if (key) gpgme_key_unref(key);
    free_keys(keys);
}
