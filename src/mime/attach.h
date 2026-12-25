/* Attach files to outgoing messages. */
#ifndef SIXOK_MIME_ATTACH_H
#define SIXOK_MIME_ATTACH_H

typedef struct Attachment { char *path; struct Attachment *next; } Attachment;

/* Queues a file path as an attachment; with_attachments reads the file. */
void add_attachment(Attachment **files, const char *path);

/* Wraps body and all files in multipart/mixed (caller frees). Without files, returns a copy of
 * body. */
char *with_attachments(const char *body, Attachment *files);

/* Frees the list. */
void free_attachments(Attachment *files);

#endif
