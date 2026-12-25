/* Send a finished message via SMTP. */
#ifndef SIXOK_NET_SMTP_H
#define SIXOK_NET_SMTP_H

#include "account/identity.h"

/* Hands the finished message to the SMTP server for all addresses in to. */
void send_mail(const Identity *id, const char *to, const char *mail, const char *password);

#endif
