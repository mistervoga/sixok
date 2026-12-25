/* Print untrusted text without control characters. */
#include "base/terminal.h"

#include <glib.h>
#include <stdint.h>
#include <stdio.h>

/* Replaces line breaks with spaces and returns 0 for unwanted characters. */
static gunichar safe_char(gunichar c) {
    if (c == '\t' || c == '\r' || c == '\n') return ' ';
    if (c < 32 || (c >= 0x7f && c <= 0x9f)) return 0;
    if ((c >= 0x202a && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069)) return 0; /* text direction overrides */
    return c;
}

/* Returns the terminal width of a character: 0, 1 or 2 columns. */
static size_t char_width(gunichar c) {
    if (g_unichar_iszerowidth(c)) return 0;
    return g_unichar_iswide(c) ? 2 : 1;
}

/* Returns the terminal width of the text. */
static size_t text_width(const char *text) {
    size_t width = 0;
    for (; *text; text = g_utf8_next_char(text)) {
        gunichar c = safe_char(g_utf8_get_char(text));
        if (c) width += char_width(c);
    }
    return width;
}

void print_cell(const char *text, size_t width, bool pad) {
    gchar *valid = g_utf8_make_valid(text, -1);
    bool cut = text_width(valid) > width;
    size_t used = 0, room = cut ? width - 1 : width;
    for (const char *p = valid; *p; p = g_utf8_next_char(p)) {
        gunichar c = safe_char(g_utf8_get_char(p));
        if (!c) continue;
        if (used + char_width(c) > room) break;
        char bytes[6]; int n = g_unichar_to_utf8(c, bytes);
        fwrite(bytes, 1, (size_t)n, stdout); used += char_width(c);
    }
    if (cut) { fputs("…", stdout); used++; }
    for (; pad && used < width; used++) putchar(' ');
    g_free(valid);
}

void print_text(const char *text) { print_cell(text, SIZE_MAX, false); }
