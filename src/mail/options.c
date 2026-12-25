/* Parse and validate command and options. */
#include "mail/options.h"

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "account/address.h"
#include "base/error.h"
#include "base/text.h"
#include "cli/help.h"
#include "config.h"

static const struct option long_options[] = {
    {"account", required_argument, NULL, 'A'}, {"attach", required_argument, NULL, 'a'},
    {"encrypt", no_argument, NULL, 'e'}, {"help", no_argument, NULL, 'h'},
    {"limit", required_argument, NULL, 'n'}, {"subject", required_argument, NULL, 's'},
    {"unread", no_argument, NULL, 'u'},
    {NULL, 0, NULL, 0}
};

/* Takes the argument of -A. If it is missing or a command follows, the user picks an account. */
static void parse_account(char **argv, MailOptions *o) {
    if (strchr(optarg, '@') || strspn(optarg, "0123456789") == strlen(optarg)) o->account = optarg;
    else if (optarg == argv[optind - 1]) { o->pick = true; optind--; }
    else fail("-A needs a number or mail address. List them: sixok account");
}

/* Assigns the operands: "mail send ADDRESS...", "account ACCOUNT", "account password ACCOUNT". */
static void parse_operands(int count, char **operands, MailOptions *o) {
    if (!count) return;
    if (o->action == ACTION_LIST) {
        if (strcmp(operands[0], "send")) fail("Unknown command: sixok mail %s. All commands: sixok", operands[0]);
        o->action = ACTION_SEND;
        for (int i = 1; i < count; i++) add_recipients(&o->to, operands[i]);
        return;
    }
    if (!strcmp(operands[0], "password")) { o->action = ACTION_PASSWORD; operands++; count--; }
    if (count > 1) fail("Too many arguments. All commands: sixok");
    if (count) o->account = operands[0];
}

int mail_options_parse(int argc, char **argv, MailOptions *o) {
    *o = (MailOptions){0};
    if (argc < 2 || !strcmp(argv[1], "-h") || !strcmp(argv[1], "--help")) { show_help(); return 0; }
    if (!strcmp(argv[1], "-V") || !strcmp(argv[1], "--version")) { puts("sixok " SIXOK_VERSION); return 0; }
    if (!strcmp(argv[1], "mail")) o->action = ACTION_LIST;
    else if (!strcmp(argv[1], "account")) o->action = ACTION_ACCOUNT;
    else fail("Unknown command: sixok %s. All commands: sixok", argv[1]);
    argv++; argc--;
    int ch;
    opterr = 0;
    while ((ch = getopt_long(argc, argv, ":A:a:ehn:s:u", long_options, NULL)) != -1) {
        switch (ch) {
        case 'A': parse_account(argv, o); break;
        case 'a': add_attachment(&o->files, optarg); break;
        case 'e': o->encrypt = true; break;
        case 'h': show_help(); return 0;
        case 'n': o->limit = (size_t)number_option(optarg, "-n", 100); break;
        case 's': o->subject = optarg; break;
        case 'u': o->unread = true; break;
        case ':':
            if (optopt == 'A') { o->pick = true; break; }
            fail("-%c needs a value. All options: sixok", optopt);
        default: fail("Unknown option: %s. All options: sixok", argv[optind - 1]);
        }
    }
    parse_operands(argc - optind, argv + optind, o);
    if (o->action != ACTION_SEND && (o->files || o->encrypt || o->subject)) fail("-a, -e and -s belong to sixok mail send.");
    if (o->action != ACTION_LIST && (o->unread || o->limit)) fail("-u and -n belong to sixok mail.");
    if (o->pick && !isatty(STDIN_FILENO)) fail("-A needs a number or mail address. List them: sixok account");
    if (o->action == ACTION_SEND && !isatty(STDIN_FILENO) && (!o->to.len || !o->subject)) fail("Usage: sixok mail send -s SUBJECT ADDRESS < FILE");
    if (o->subject && strpbrk(o->subject, "\r\n")) fail("The subject must not contain line breaks.");
    if (!o->limit) o->limit = 10;
    return -1;
}

void mail_options_free(MailOptions *o) {
    free(o->to.s); free(o->typed_subject); free_attachments(o->files);
}
