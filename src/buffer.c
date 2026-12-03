#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "buffer.h"

void buf_add(Buf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        b->cap = (b->len + n + 1) * 2;
        b->data = realloc(b->data, b->cap);
        if (!b->data) { fputs("Error: memory ലഭ്യമല്ല\n", stderr); exit(1); }
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}
void buf_str(Buf *b, const char *s) { buf_add(b, s, strlen(s)); }
void buf_ch(Buf *b, char c) { buf_add(b, &c, 1); }
