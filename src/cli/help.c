/* Usage text. */
#include "cli/help.h"

#include <stdio.h>

void show_help(void) {
    puts("sixok mail                List the newest messages\n"
         "sixok mail send           Write and send a message\n"
         "sixok account             Switch the active account\n"
         "sixok account password    Set a new password\n\n"
         "sixok mail [OPTION]...\n"
         "  -u, --unread           Unread messages only\n"
         "  -n, --limit COUNT      1 to 100, default 10\n\n"
         "sixok mail send [OPTION]... [ADDRESS]...\n"
         "  -s, --subject SUBJECT  Subject\n"
         "  -a, --attach FILE      Attachment, may be repeated\n"
         "  -e, --encrypt          Encrypt\n\n"
         "Global:\n"
         "  -A, --account ACCOUNT  Number or address, for this call only;\n"
         "                         prompts for a choice if omitted\n"
         "  -h, --help             Show this help\n"
         "  -V, --version          Show the version (sixok -V)");
}
