/* Choose between the Thunderbird accounts. */
#include "account/accounts.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "account/storage.h"
#include "base/ask.h"
#include "base/buffer.h"
#include "base/error.h"
#include "base/file.h"
#include "base/memory.h"
#include "base/text.h"

/* Checks whether the entry holds the mail address of an identity. */
static bool is_address(const Pref *p) {
    size_t n = strlen(p->key);
    return n > 24 && !strncmp(p->key, "mail.identity.", 14) && !strcmp(p->key + n - 10, ".useremail") && *p->value;
}

/* Checks whether the same address occurs again later in the list. */
static bool is_repeated(const Pref *p) {
    for (const Pref *q = p->next; q; q = q->next) if (is_address(q) && !strcasecmp(p->value, q->value)) return true;
    return false;
}

/* Returns account number wanted (starting at 1) or NULL. */
static const char *account_at(Pref *prefs, size_t wanted) {
    size_t count = 0;
    for (Pref *p = prefs; p; p = p->next)
        if (is_address(p) && !is_repeated(p) && ++count == wanted) return p->value;
    return NULL;
}

/* Returns the first address of the Thunderbird default account or "". */
static const char *thunderbird_account(Pref *prefs) {
    Buf name = {0}, prefix = {0};
    printbuf(&name, "%s.identities", pref(prefs, "mail.accountmanager.", "defaultaccount"));
    char *ids = copy(pref(prefs, "mail.account.", name.s));
    ids[strcspn(ids, ",")] = '\0';
    printbuf(&prefix, "mail.identity.%s.", trim(ids));
    const char *email = pref(prefs, prefix.s, "useremail");
    free(name.s); free(ids); free(prefix.s); return email;
}

/* Prints the numbered list to the stream. */
static void print_accounts(FILE *stream, Pref *prefs, const char *current) {
    const char *email;
    for (size_t i = 1; (email = account_at(prefs, i)); i++)
        fprintf(stream, "%c %zu  %s\n", strcasecmp(email, current) ? ' ' : '*', i, email);
}

void list_accounts(Pref *prefs, const char *current) { print_accounts(stdout, prefs, current); }

char *find_identity(Pref *prefs, const char *email) {
    for (Pref *p = prefs; p; p = p->next)
        if (is_address(p) && !strcasecmp(p->value, email)) return slice(p->key, strlen(p->key) - 9);
    fail("%s not found in Thunderbird. Choose an account: sixok account", *email ? email : "Default account");
}

char *current_account(Pref *prefs, const char *home) {
    char *path = storage_path(home, "account"), *saved = access(path, R_OK) ? copy("") : read_file(path);
    free(path);
    char *email = copy(trim(saved)); free(saved);
    for (size_t i = 1; *email && account_at(prefs, i); i++)
        if (!strcasecmp(account_at(prefs, i), email)) return email;
    free(email); return copy(thunderbird_account(prefs));
}

void save_account(const char *home, const char *email) { storage_save(home, "account", email); }

/* Like resolve_account, but returns NULL instead of exiting. */
static char *match_account(Pref *prefs, const char *choice) {
    char *end = NULL; unsigned long number = strtoul(choice, &end, 10);
    if (*choice && !*end) { const char *email = account_at(prefs, number); return email ? copy(email) : NULL; }
    const char *email;
    for (size_t i = 1; (email = account_at(prefs, i)); i++) if (!strcasecmp(email, choice)) return copy(email);
    return NULL;
}

char *resolve_account(Pref *prefs, const char *choice, const char *current) {
    char *email = match_account(prefs, choice);
    if (email) return email;
    print_accounts(stderr, prefs, current);
    fail("Unknown account: %s", choice);
}

char *pick_account(Pref *prefs, const char *current) {
    if (!account_at(prefs, 1)) fail("No accounts found in Thunderbird.");
    print_accounts(stderr, prefs, current);
    for (;;) {
        char *choice = ask("Account number (Enter = keep *): ");
        if (!choice) fail("Cancelled.");
        char *email = *choice ? match_account(prefs, choice) : *current ? copy(current) : NULL;
        free(choice);
        if (email) return email;
        fputs("Please enter a number from the list.\n", stderr);
    }
}
