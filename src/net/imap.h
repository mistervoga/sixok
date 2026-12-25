/* Read-only IMAP requests to the inbox. */
#ifndef SIXOK_NET_IMAP_H
#define SIXOK_NET_IMAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "account/identity.h"
#include "base/buffer.h"

/* Runs an IMAP command; select opens the inbox first. Returns the response (caller frees). */
Buf imap_request(const Identity *id, const char *password, bool select, const char *command);

/* Fetches date, sender and subject of count UIDs over one connection without marking them as
 * read. Returns a NULL-terminated list (caller frees everything). */
char **fetch_headers(const Identity *id, const char *password, const uint32_t *uids, size_t count);

#endif
