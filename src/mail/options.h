/* Parse and validate command and options. */
#ifndef SIXOK_MAIL_OPTIONS_H
#define SIXOK_MAIL_OPTIONS_H

#include <stdbool.h>
#include <stddef.h>

#include "base/buffer.h"
#include "mime/attach.h"

typedef enum { ACTION_LIST, ACTION_SEND, ACTION_ACCOUNT, ACTION_PASSWORD } Action;

typedef struct {
    Action action;
    bool encrypt, unread, pick;     /* pick: -A without a value, let the user choose */
    const char *account, *subject;  /* account: number or address */
    char *typed_subject;
    size_t limit;
    Buf to;
    Attachment *files;
} MailOptions;

/* Parses and validates the arguments. Returns -1 to continue, otherwise the exit status. */
int mail_options_parse(int argc, char **argv, MailOptions *o);

/* Frees recipients, subject and attachments. */
void mail_options_free(MailOptions *o);

#endif
