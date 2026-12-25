/* Thunderbird signature as text and HTML. */
#include "account/signature.h"

#include <libxml/HTMLparser.h>
#include <libxml/tree.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "account/identity.h"
#include "base/buffer.h"
#include "base/error.h"
#include "base/memory.h"
#include "base/text.h"

/* Compares the element name, ignoring case. */
static bool tag(xmlNode *n, const char *name) { return !xmlStrcasecmp(n->name, BAD_CAST name); }

/* Collects the visible text of an HTML tree; links follow in <>. */
static void plain_nodes(Buf *b, xmlNode *node) {
    for (xmlNode *n = node; n; n = n->next) {
        if (n->type == XML_TEXT_NODE || n->type == XML_CDATA_SECTION_NODE) { append(b, (char *)n->content); continue; }
        if (n->type != XML_ELEMENT_NODE || tag(n, "head") || tag(n, "style") || tag(n, "script")) continue;
        bool block = tag(n, "div") || tag(n, "p") || tag(n, "pre") || tag(n, "summary") || tag(n, "details");
        if (block || tag(n, "br")) append(b, "\n");
        plain_nodes(b, n->children);
        if (tag(n, "a")) {
            xmlChar *href = xmlGetProp(n, BAD_CAST "href");
            if (href && *href) printbuf(b, " <%s>", (char *)href);
            xmlFree(href);
        }
        if (block) append(b, "\n");
    }
}

char *plain_signature(const Identity *id) {
    if (!id->html || !*id->signature) return copy(id->signature);
    htmlDocPtr doc = htmlReadMemory(id->signature, (int)strlen(id->signature), NULL, "UTF-8",
                                   HTML_PARSE_NONET | HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING);
    if (!doc) fail("Cannot parse the HTML signature.");
    Buf raw = {0}, out = {0}; plain_nodes(&raw, xmlDocGetRootElement(doc));
    char *save = NULL; bool gap = false;
    /* Keep line breaks, drop HTML indentation. */
    for (char *line = strtok_r(raw.s ? raw.s : (char *)"", "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        char *s = trim(line);
        if (!*s) { gap = true; continue; }
        if (out.len) append(&out, gap ? "\n\n" : "\n");
        append(&out, s); gap = false;
    }
    xmlFreeDoc(doc); free(raw.s); return take(&out);
}

char *html_body(const char *text, const Identity *id) {
    xmlChar *escaped = xmlEncodeSpecialChars(NULL, BAD_CAST text);
    if (!escaped) fail("Cannot create the HTML text.");
    Buf intro = {0}, out = {0};
    printbuf(&intro, "<div style=\"white-space:pre-wrap\">%s</div><br>", (char *)escaped);
    if (id->separator) append(&intro, "<div>-- </div>");
    const char *body = strcasestr(id->signature, "<body");
    const char *end = body ? strchr(body, '>') : NULL;
    if (end) {
        appendn(&out, id->signature, (size_t)(end + 1 - id->signature));
        append(&out, intro.s); append(&out, end + 1);
    } else { append(&out, "<html><body>"); append(&out, intro.s); append(&out, id->signature); append(&out, "</body></html>"); }
    xmlFree(escaped); free(intro.s); return take(&out);
}
