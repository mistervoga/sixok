/* Encode and decode Base64. */
#ifndef SIXOK_BASE_BASE64_H
#define SIXOK_BASE_BASE64_H

#include <stdbool.h>
#include <stddef.h>

#include "base/buffer.h"

/* Appends n encoded bytes; wrap breaks lines after 76 characters. */
void base64(Buf *out, const unsigned char *s, size_t n, bool wrap);

/* Decodes and skips invalid characters. */
Buf decode_base64(const char *s);

#endif
