/* Read-only IMAP requests to the inbox. */
#include "net/imap.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "base/error.h"
#include "base/memory.h"
#include "net/curl.h"

/* Appends a request to config; further ones are separated by "next". */
static void add_request(Buf *config, const Identity *id, const char *password, bool select, const char *command) {
    if (!*id->imap_host) fail("%s has no IMAP mailbox in Thunderbird.", id->email);
    if (id->imap_tls != 2 && id->imap_tls != 3) fail("IMAP is configured without TLS in Thunderbird.");
    Buf url = {0};
    printbuf(&url, "%s://%s:%d/%s", id->imap_tls == 3 ? "imaps" : "imap", id->imap_host, id->imap_port, select ? "INBOX" : "");
    if (config->len) append(config, "next\n");
    curl_setting(config, "url", url.s); free(url.s);
    curl_login(config, id->imap_user, password);
    curl_setting(config, "request", command);
    curl_defaults(config);
}

Buf imap_request(const Identity *id, const char *password, bool select, const char *command) {
    Buf config = {0}; add_request(&config, id, password, select, command);
    return curl_run(&config, NULL);
}

char **fetch_headers(const Identity *id, const char *password, const uint32_t *uids, size_t count) {
    Buf config = {0};
    for (size_t i = 0; i < count; i++) {
        /* curl prints only one message per request; "next" reuses the connection. */
        Buf command = {0};
        printbuf(&command, "UID FETCH %u BODY.PEEK[HEADER.FIELDS (DATE FROM SUBJECT)]", uids[i]);
        add_request(&config, id, password, true, command.s); free(command.s);
    }
    Buf response = curl_run(&config, NULL);
    char **headers = alloc((count + 1) * sizeof *headers); size_t found = 0;
    const char *p = response.s, *stop = response.s + response.len;
    while (found < count && (p = strstr(p, "* "))) {
        const char *end = strchr(p, '\n'), *brace = strchr(p, '{');
        if (!end) break;
        if (!brace || brace > end) { p = end + 1; continue; }
        errno = 0; unsigned long size = strtoul(brace + 1, NULL, 10);
        if (errno || size > (size_t)(stop - end - 1)) fail("Incomplete IMAP response.");
        headers[found++] = slice(end + 1, size);
        p = end + 1 + size;
    }
    free(response.s); return headers;
}
