/* Decode quoted-printable. */
#ifndef SIXOK_MIME_QUOTED_H
#define SIXOK_MIME_QUOTED_H

#include <stdbool.h>

#include "base/buffer.h"

/* Decodes quoted-printable; word enables the header rule "_ is a space". */
Buf decode_qp(const char *s, bool word);

#endif
