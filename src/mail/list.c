/* List the newest messages. */
#include "mail/list.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#include "base/buffer.h"
#include "base/error.h"
#include "base/memory.h"
#include "base/terminal.h"
#include "mime/header.h"
#include "mime/header_text.h"
#include "net/imap.h"

/* curl rejects response lines above 64 KiB; 5000 UIDs always fit. */
enum { SEARCH_WINDOW = 5000, DATE_WIDTH = 16 };

/* Comparison for qsort: highest UID first. */
static int newest_first(const void *a, const void *b) {
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x > y ? -1 : x < y ? 1 : 0;
}

/* Reads a number such as "MESSAGES 42" from the STATUS response. */
static unsigned long status_value(const char *response, const char *name) {
    const char *p = strstr(response, "* STATUS ");
    if (p) p = strrchr(p, '(');
    if (p) p = strcasestr(p, name);
    if (!p) fail("Invalid IMAP status response.");
    p += strlen(name);
    char *end = NULL; errno = 0; unsigned long n = strtoul(p, &end, 10);
    if (errno || end == p) fail("Invalid IMAP status response.");
    return n;
}

/* Reads the UIDs of a SEARCH response, newest first (caller frees); NULL if the line is
 * missing. */
static uint32_t *parse_uids(const char *response, size_t *count) {
    const char *p = strcasestr(response, "* SEARCH");
    *count = 0;
    if (!p) return NULL; /* Some servers omit the line when nothing matches. */
    p += 8;
    uint32_t *uids = alloc(SEARCH_WINDOW * sizeof *uids);
    while (*p == ' ' && isdigit((unsigned char)p[1])) {
        char *end = NULL; errno = 0; unsigned long n = strtoul(p + 1, &end, 10);
        if (errno || !n || n > UINT32_MAX || *count == SEARCH_WINDOW) fail("Invalid IMAP search response.");
        uids[(*count)++] = (uint32_t)n; p = end;
    }
    qsort(uids, *count, sizeof *uids, newest_first);
    return uids;
}

/* Searches in windows from the end of the mailbox until limit UIDs are found (caller frees). */
static uint32_t *newest_uids(const Identity *id, const char *password, bool unread, unsigned long messages, size_t limit, size_t *count) {
    uint32_t *uids = alloc(limit * sizeof *uids);
    unsigned long window = unread ? SEARCH_WINDOW : limit, high = messages;
    *count = 0;
    while (high && *count < limit) {
        unsigned long low = high > window ? high - window + 1 : 1;
        Buf command = {0}; printbuf(&command, "UID SEARCH %lu:%lu%s", low, high, unread ? " UNSEEN" : "");
        Buf response = imap_request(id, password, true, command.s); free(command.s);
        size_t found = 0; uint32_t *part = parse_uids(response.s, &found); free(response.s);
        for (size_t i = 0; i < found && *count < limit; i++) uids[(*count)++] = part[i];
        free(part); high = low - 1;
    }
    return uids;
}

/* Converts a Date header to local time "YYYY-MM-DD HH:MM", "?" if invalid. */
static void local_date(const char *header, char out[DATE_WIDTH + 1]) {
    const char *comma = strchr(header, ','), *start = comma ? comma + 1 : header;
    struct tm tm = {0}, local;
    char *rest = strptime(start, " %d %b %Y %H:%M", &tm);
    strcpy(out, "?");
    if (!rest) return;
    if (*rest == ':') { char *seconds = strptime(rest, ":%S", &tm); if (seconds) rest = seconds; }
    struct tm zone = {0};
    long offset = strptime(rest, " %z", &zone) ? zone.tm_gmtoff : 0; /* "GMT" or no zone: UTC. */
    time_t instant = timegm(&tm) - offset;
    if (localtime_r(&instant, &local) && !strftime(out, DATE_WIDTH + 1, "%Y-%m-%d %H:%M", &local)) strcpy(out, "?");
}

/* Returns a header decoded to UTF-8 (caller frees). */
static char *decoded_value(const char *headers, const char *name) {
    char *value = header_value(headers, name), *decoded = decode_header(value);
    free(value); return decoded;
}

/* Returns the terminal width, 0 for a pipe or file. */
static size_t terminal_width(void) {
    struct winsize size;
    if (!isatty(STDOUT_FILENO)) return 0;
    return ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) || !size.ws_col ? 80 : size.ws_col;
}

/* Prints one message per line; width 0 means uncut and tab-separated. */
static void print_row(const char *headers, size_t width) {
    char *raw_date = header_value(headers, "Date"), date[DATE_WIDTH + 1];
    char *from = decoded_value(headers, "From"), *subject = decoded_value(headers, "Subject");
    local_date(raw_date, date);
    if (!width) { /* Pipe or file: uncut, tab-separated. */
        printf("%s\t", date); print_text(from); putchar('\t'); print_text(subject);
    } else {
        size_t sender = width >= 100 ? 34 : 22, used = DATE_WIDTH + 2 + sender + 2;
        printf("%-*s  ", DATE_WIDTH, date); print_cell(from, sender, true); fputs("  ", stdout);
        print_cell(subject, width > used + 10 ? width - used : 10, false);
    }
    putchar('\n');
    free(raw_date); free(from); free(subject);
}

void mail_list(const Identity *id, const char *password, bool unread, size_t limit) {
    Buf status = imap_request(id, password, false, "STATUS INBOX (MESSAGES UNSEEN)");
    unsigned long messages = status_value(status.s, "MESSAGES "), unseen = status_value(status.s, "UNSEEN ");
    free(status.s);
    unsigned long total = unread ? unseen : messages;
    if (!total) { fputs(unread ? "No unread messages.\n" : "No messages.\n", stderr); return; }

    size_t count = 0, width = terminal_width();
    uint32_t *uids = newest_uids(id, password, unread, messages, limit, &count);
    char **headers = count ? fetch_headers(id, password, uids, count) : NULL;
    for (size_t i = 0; headers && headers[i]; i++) { print_row(headers[i], width); free(headers[i]); }
    if (total > count) fprintf(stderr, "Showing %zu of %lu; use -n for more.\n", count, total);
    free(headers); free(uids);
}
