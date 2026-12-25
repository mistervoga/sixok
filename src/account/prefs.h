/* Mail settings from the Thunderbird prefs.js. */
#ifndef SIXOK_ACCOUNT_PREFS_H
#define SIXOK_ACCOUNT_PREFS_H

typedef struct Pref { char *key, *value; struct Pref *next; } Pref;

/* Reads all entries starting with "mail.". Release with free_prefs. */
Pref *read_prefs(const char *profile);

/* Returns the value of prefix+name or "". Owned by the list. */
const char *pref(Pref *p, const char *prefix, const char *name);

/* Frees the list. */
void free_prefs(Pref *prefs);

#endif
