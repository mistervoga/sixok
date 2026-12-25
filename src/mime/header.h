/* Read headers. */
#ifndef SIXOK_MIME_HEADER_H
#define SIXOK_MIME_HEADER_H

/* Returns the unfolded value of a header, "" if it is missing (caller frees). */
char *header_value(const char *headers, const char *name);

#endif
