/* Random identifiers for MIME boundaries and message IDs. */
#include "base/random.h"

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/random.h>

#include "base/error.h"

void random_hex(char out[33]) {
    unsigned char bytes[16]; size_t done = 0;
    while (done < sizeof bytes) {
        ssize_t n = getrandom(bytes + done, sizeof bytes - done, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) fail("No random source available.");
        done += (size_t)n;
    }
    for (size_t i = 0; i < sizeof bytes; i++) snprintf(out + i * 2, 3, "%02x", bytes[i]);
}
