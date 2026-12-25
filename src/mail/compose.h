/* Ask for missing message details in the terminal. */
#ifndef SIXOK_MAIL_COMPOSE_H
#define SIXOK_MAIL_COMPOSE_H

#include "mail/options.h"

/* Asks for recipients and subject unless given as arguments. */
void ask_missing(MailOptions *o);

/* Opens $VISUAL, $EDITOR or Vim for the message text (caller frees). Without an editor, reads
 * line by line until Ctrl+D. */
char *write_text(void);

#endif
