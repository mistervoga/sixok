/* Encode and decode Base64. */
#include "base/base64.h"

#include <glib.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "base/buffer.h"
#include "base/error.h"

void base64(Buf *out, const unsigned char *s, size_t n, bool wrap) {
    static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t col = 0;
    for (size_t i = 0; i < n; i += 3) {
        unsigned a = s[i], b = i + 1 < n ? s[i + 1] : 0, c = i + 2 < n ? s[i + 2] : 0;
        char v[4] = {table[a >> 2], table[((a & 3) << 4) | (b >> 4)],
                     i + 1 < n ? table[((b & 15) << 2) | (c >> 6)] : '=', i + 2 < n ? table[c & 63] : '='};
        appendn(out, v, 4); col += 4;
        if (wrap && col == 76) { append(out, "\r\n"); col = 0; }
    }
    if (wrap && col) append(out, "\r\n");
}

Buf decode_base64(const char *s) {
    /* GLib skips invalid characters, so a broken header does not stop a listing. */
    gsize n = 0; guchar *data = g_base64_decode(s, &n);
    Buf out = {0}; appendn(&out, data, n); g_free(data); return out;
}
