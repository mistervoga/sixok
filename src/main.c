/* sixok: entry point. */
#include <stdlib.h>
#include <unistd.h>

#include "mail/mail.h"

/* Sets GPG_TTY so that GnuPG can ask for the passphrase in the terminal, then starts. */
int main(int argc, char **argv) {
    const char *terminal = isatty(STDIN_FILENO) ? ttyname(STDIN_FILENO) : NULL;
    if (terminal) setenv("GPG_TTY", terminal, 0);
    return mail_main(argc, argv);
}
