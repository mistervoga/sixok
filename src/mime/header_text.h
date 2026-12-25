/* Encode and decode header text according to RFC 2047. */
#ifndef SIXOK_MIME_HEADER_TEXT_H
#define SIXOK_MIME_HEADER_TEXT_H

#include "base/buffer.h"

/* Appends header text; anything but simple ASCII is encoded according to RFC 2047. */
void encoded_header(Buf *b, const char *s);

/* Decodes RFC 2047 words to UTF-8 (caller frees). */
char *decode_header(const char *s);

#endif
