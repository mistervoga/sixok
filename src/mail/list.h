/* List the newest messages. */
#ifndef SIXOK_MAIL_LIST_H
#define SIXOK_MAIL_LIST_H

#include <stdbool.h>
#include <stddef.h>

#include "account/identity.h"

/* Prints the newest limit messages, newest first. Cut to fit a terminal, tab-separated
 * otherwise. */
void mail_list(const Identity *id, const char *password, bool unread, size_t limit);

#endif
