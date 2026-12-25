/* Print untrusted text without control characters. */
#ifndef SIXOK_BASE_TERMINAL_H
#define SIXOK_BASE_TERMINAL_H

#include <stdbool.h>
#include <stddef.h>

/* Prints text without control characters to stdout. */
void print_text(const char *text);

/* Like print_text, but at most width columns wide; "…" marks cut text, pad fills up with
 * spaces. */
void print_cell(const char *text, size_t width, bool pad);

#endif
