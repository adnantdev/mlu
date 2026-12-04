#include <string.h>
#include "lexer.h"
#include "keywords.h"

static int is_space(char c) { return c == ' ' || c == '\t' || c == '\r'; }
static int is_digit(char c) { return c >= '0' && c <= '9'; }

/* Bytes 0x80 and above are the parts of UTF-8 letters, so Malayalam
 * letters can be used in names. */
static int is_name_start(unsigned char c) {
    return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80;
}
static int is_name_char(unsigned char c) {
    return is_name_start(c) || is_digit((char)c);
}

/* Characters that end a word: space, quote, comment, = or end of line. */
static int ends_word(char c) {
    return is_space(c) || c == '"' || c == '#' || c == '=' || c == '\n' || c == '\0';
}

size_t word_length(const char *s) {
    const char *q = s;
    while (!ends_word(*q)) q++;
    return (size_t)(q - s);
}

static int is_word(const char *s, size_t n, const char *kw) {
    return n == strlen(kw) && memcmp(s, kw, n) == 0;
}

void lexer_init(Lexer *lx, const char *src) {
    lx->p = src;
    lx->line = 1;
}

Token next_token(Lexer *lx) {
    const char *p = lx->p;
    while (is_space(*p)) p++;
    if (*p == '#')                                 /* comment: skip to end of line */
        while (*p && *p != '\n') p++;

    Token t;
    t.start = p;
    t.line = lx->line;
    t.closed = 0;
    const char *q = p + 1;                         /* end of the token */

    if (*p == '\0') {
        t.kind = TOK_END;
        q = p;
    } else if (*p == '\n') {
        t.kind = TOK_NEWLINE;
        lx->line++;
    } else if (*p == '"') {
        t.kind = TOK_STRING;
        while (*q && *q != '\n' && *q != '"') {
            if (*q == '\\' && q[1] && q[1] != '\n') q++;   /* skip the escaped character */
            q++;
        }
        if (*q == '"') { t.closed = 1; q++; }
    } else if (is_digit(*p)) {
        t.kind = TOK_NUMBER;
        while (is_digit(*q)) q++;
    } else if (is_name_start((unsigned char)*p)) {
        while (is_name_char((unsigned char)*q)) q++;
        size_t n = (size_t)(q - p);
        /* a keyword must stand alone: "print+" or "print2" is not the keyword */
        if (ends_word(*q) && (is_word(p, n, KW_PRINT) || is_word(p, n, KW_PRINT_EN)))
            t.kind = TOK_PRINT;
        else
            t.kind = TOK_NAME;
    } else if (*p == '=') {
        t.kind = TOK_EQUALS;
    } else if (*p == '+') {
        t.kind = TOK_PLUS;
    } else if (*p == '-') {
        t.kind = TOK_MINUS;
    } else if (*p == '*') {
        t.kind = TOK_STAR;
    } else if (*p == '/') {
        t.kind = TOK_SLASH;
    } else if (*p == '(') {
        t.kind = TOK_LPAREN;
    } else if (*p == ')') {
        t.kind = TOK_RPAREN;
    } else {
        t.kind = TOK_OTHER;
    }

    t.len = (size_t)(q - p);
    lx->p = q;
    return t;
}

void string_value(const Token *t, Buf *out) {
    const char *q = t->start + 1;                  /* after the opening " */
    const char *end = t->start + t->len - 1;       /* the closing " */
    for (; q < end; q++) {
        char c = *q;
        if (c == '\\' && q + 1 < end) {
            c = *++q;
            if (c == 'n') c = '\n';
            else if (c == 't') c = '\t';
        }
        buf_ch(out, c);
    }
}
