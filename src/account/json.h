/* Decode JSON strings from prefs.js. */
#ifndef SIXOK_ACCOUNT_JSON_H
#define SIXOK_ACCOUNT_JSON_H

/* Decodes the string at *p and moves *p past the closing quote. */
char *json_string(const char **p);

#endif
