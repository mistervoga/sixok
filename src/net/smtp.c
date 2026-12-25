/* Send a finished message via SMTP. */
#include "net/smtp.h"

#include <stdlib.h>
#include <string.h>

#include "account/address.h"
#include "base/buffer.h"
#include "base/error.h"
#include "base/memory.h"
#include "base/text.h"
#include "net/curl.h"

void send_mail(const Identity *id, const char *to, const char *mail, const char *password) {
    if (!*id->host) fail("%s has no SMTP server in Thunderbird.", id->email);
    if (id->tls != 2 && id->tls != 3) fail("SMTP is configured without TLS in Thunderbird.");
    if (!valid_address(id->email)) fail("Invalid sender address in Thunderbird: %s", id->email);
    Buf url = {0}, config = {0};
    printbuf(&url, "%s://%s:%d", id->tls == 3 ? "smtps" : "smtp", id->host, id->port);
    curl_setting(&config, "url", url.s); free(url.s);
    curl_login(&config, id->user, password);
    curl_setting(&config, "mail-from", id->email);
    char *list = copy(to), *save = NULL;
    for (char *p = strtok_r(list, ",", &save); p; p = strtok_r(NULL, ",", &save)) curl_setting(&config, "mail-rcpt", trim(p));
    free(list);
    curl_defaults(&config);
    Buf response = curl_run(&config, mail); free(response.s);
}
