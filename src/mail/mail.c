/* Run the commands. */
#include "mail/mail.h"

#include <gpgme.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "account/accounts.h"
#include "account/identity.h"
#include "account/login.h"
#include "account/prefs.h"
#include "account/profile.h"
#include "base/error.h"
#include "mail/list.h"
#include "mail/options.h"
#include "mail/send.h"
#include "pgp/gpg.h"

/* sixok account: list the accounts or switch the active one. */
static void change_account(Pref *prefs, const char *home, const char *current, const MailOptions *o) {
    if (!o->account && !isatty(STDIN_FILENO)) { list_accounts(prefs, current); return; }
    char *email = o->account ? resolve_account(prefs, o->account, current) : pick_account(prefs, current);
    save_account(home, email);
    printf("Active account: %s\n", email); free(email);
}

/* Logs in to the account and runs the actual command. */
static void run_action(Pref *prefs, const char *home, const char *email, MailOptions *o) {
    Identity id = identity_from(prefs, email);
    if (!xmlCheckUTF8(BAD_CAST id.name) || !xmlCheckUTF8(BAD_CAST id.signature)) fail("Name and signature in Thunderbird must be UTF-8.");
    gpgme_check_version(NULL);
    gpgme_ctx_t ctx = context();
    char *password = login(ctx, &id, prefs, home, o->action == ACTION_PASSWORD);
    switch (o->action) {
    case ACTION_SEND: mail_send(ctx, &id, password, o); break;
    case ACTION_LIST: mail_list(&id, password, o->unread, o->limit); break;
    case ACTION_ACCOUNT: case ACTION_PASSWORD: break;
    }
    explicit_bzero(password, strlen(password)); free(password);
    gpgme_release(ctx); free_identity(&id);
}

int mail_main(int argc, char **argv) {
    MailOptions o; int status = mail_options_parse(argc, argv, &o);
    if (status >= 0) { mail_options_free(&o); return status; }
    const char *home = getenv("HOME");
    if (!home || !*home) fail("HOME is not set.");
    setlocale(LC_CTYPE, "");

    char *profile = find_profile(home);
    Pref *prefs = read_prefs(profile);
    char *current = current_account(prefs, home);
    if (o.action == ACTION_ACCOUNT) change_account(prefs, home, current, &o);
    else {
        char *email = o.account ? resolve_account(prefs, o.account, current) : o.pick || !*current ? pick_account(prefs, current) : strdup(current);
        if (!email) fail("Out of memory.");
        run_action(prefs, home, email, &o); free(email);
    }
    free(current); free_prefs(prefs); free(profile); mail_options_free(&o);
    xmlCleanupParser();
    return 0;
}
