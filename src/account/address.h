/* Validate mail addresses and collect recipients. */
#ifndef SIXOK_ACCOUNT_ADDRESS_H
#define SIXOK_ACCOUNT_ADDRESS_H

#include <stdbool.h>

#include "base/buffer.h"

/* Validates a plain ASCII mail address without a display name. */
bool valid_address(const char *s);

/* Validates a comma-separated list of at least one address. */
bool valid_recipients(const char *value);

/* Validates a list of addresses and appends it to to; exits if one is invalid. */
void add_recipients(Buf *to, const char *value);

#endif
