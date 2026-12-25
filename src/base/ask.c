/* Ask questions in the terminal. */
#include "base/ask.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>

#include "base/memory.h"
#include "base/text.h"

char *ask(const char *question) {
    fputs(question, stderr);
    char *line = NULL; size_t size = 0;
    if (getline(&line, &size, stdin) < 0) { free(line); fputc('\n', stderr); return NULL; }
    char *answer = copy(trim(line));
    free(line); return answer;
}

bool ask_yes(const char *question) {
    for (;;) {
        fputs(question, stderr);
        char *answer = ask(" (y/n): ");
        if (!answer) return false;
        bool yes = !strcasecmp(answer, "y") || !strcasecmp(answer, "yes");
        bool no = !strcasecmp(answer, "n") || !strcasecmp(answer, "no");
        free(answer);
        if (yes || no) return yes;
        fputs("Please enter y or n.\n", stderr);
    }
}
