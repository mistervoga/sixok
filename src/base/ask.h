/* Ask questions in the terminal. */
#ifndef SIXOK_BASE_ASK_H
#define SIXOK_BASE_ASK_H

#include <stdbool.h>

/* Asks a question on stderr. Returns the trimmed answer (caller frees), NULL on Ctrl+D. */
char *ask(const char *question);

/* Repeats the question until the answer is y or n. Ctrl+D counts as no. */
bool ask_yes(const char *question);

#endif
