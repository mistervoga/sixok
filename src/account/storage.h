/* Files kept in ~/.config/sixok. */
#ifndef SIXOK_ACCOUNT_STORAGE_H
#define SIXOK_ACCOUNT_STORAGE_H

/* Returns the path of a file in ~/.config/sixok (caller frees). */
char *storage_path(const char *home, const char *name);

/* Writes text to ~/.config/sixok/name, replacing the file atomically with mode 0600. */
void storage_save(const char *home, const char *name, const char *text);

#endif
