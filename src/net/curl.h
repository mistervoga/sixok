/* Run curl; credentials are only passed through anonymous memory. */
#ifndef SIXOK_NET_CURL_H
#define SIXOK_NET_CURL_H

#include "base/buffer.h"

#define EXIT_LOGIN 3 /* The server rejects the login. */

/* Runs curl with config and an optional upload on stdin. Clears config and returns stdout
 * (caller frees). Errors exit the program, a rejected login with EXIT_LOGIN. */
Buf curl_run(Buf *config, const char *upload);

/* Appends an escaped "key = value" line. */
void curl_setting(Buf *b, const char *key, const char *value);

/* Appends the common settings: mandatory TLS, timeouts, allowed protocols. */
void curl_defaults(Buf *config);

/* Appends user and password. */
void curl_login(Buf *config, const char *user, const char *password);

#endif
