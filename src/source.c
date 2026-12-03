#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "source.h"

char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *s = malloc(n + 1);
    if (fread(s, 1, n, f) != (size_t)n) { fclose(f); free(s); return NULL; }
    s[n] = '\0';
    fclose(f);
    return s;
}

/* Old-style chillu (consonant + virama + ZWJ) -> atomic chillu, so the
 * keyword matches however the user typed it. Also strips a UTF-8 BOM. */
char *normalize(char *src) {
    static const struct { unsigned char base[3]; unsigned char chillu[3]; } map[] = {
        {{0xE0, 0xB4, 0xA3}, {0xE0, 0xB5, 0xBA}},  /* ണ -> ൺ */
        {{0xE0, 0xB4, 0xA8}, {0xE0, 0xB5, 0xBB}},  /* ന -> ൻ */
        {{0xE0, 0xB4, 0xB0}, {0xE0, 0xB5, 0xBC}},  /* ര -> ർ */
        {{0xE0, 0xB4, 0xB2}, {0xE0, 0xB5, 0xBD}},  /* ല -> ൽ */
        {{0xE0, 0xB4, 0xB3}, {0xE0, 0xB5, 0xBE}},  /* ള -> ൾ */
    };
    static const unsigned char vz[6] = {0xE0, 0xB5, 0x8D, 0xE2, 0x80, 0x8D}; /* virama + ZWJ */
    unsigned char *p = (unsigned char *)src;
    if (p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) p += 3;
    size_t n = strlen((char *)p);
    char *out = malloc(n + 1);
    size_t o = 0;
    for (size_t i = 0; i < n;) {
        int done = 0;
        if (i + 9 <= n && memcmp(p + i + 3, vz, 6) == 0) {
            for (int k = 0; k < 5; k++) {
                if (memcmp(p + i, map[k].base, 3) == 0) {
                    memcpy(out + o, map[k].chillu, 3);
                    o += 3; i += 9; done = 1;
                    break;
                }
            }
        }
        if (!done) out[o++] = (char)p[i++];
    }
    out[o] = '\0';
    return out;
}
