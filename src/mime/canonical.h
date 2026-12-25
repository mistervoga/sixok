/* Normalize line endings to CRLF. */
#ifndef SIXOK_MIME_CANONICAL_H
#define SIXOK_MIME_CANONICAL_H

/* Converts all line endings to CRLF (caller frees). The signature covers exactly these bytes. */
char *canonical(const char *s);

#endif
