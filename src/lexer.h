#ifndef MLU_LEXER_H
#define MLU_LEXER_H
#include <stddef.h>
#include "buffer.h"

/* The lexer cuts the source into tokens. It never reports errors itself:
 * a bad token (like a string with no closing quote) is reported by the
 * parser when it uses it, so errors always come out in source order. */

typedef enum {
    TOK_END,       /* end of the file */
    TOK_NEWLINE,   /* end of a line */
    TOK_NAME,      /* a variable name */
    TOK_PRINT,     /* the keyword എഴുതുക or print */
    TOK_NUMBER,    /* a whole number: 25 (the - of -3 is TOK_MINUS) */
    TOK_STRING,    /* "text" (see Token.closed) */
    TOK_EQUALS,    /* = */
    TOK_PLUS,      /* + */
    TOK_MINUS,     /* - */
    TOK_STAR,      /* * */
    TOK_SLASH,     /* / */
    TOK_LPAREN,    /* ( */
    TOK_RPAREN,    /* ) */
    TOK_OTHER      /* any other character */
} TokenKind;

typedef struct {
    TokenKind kind;
    const char *start;   /* where the token begins in the source */
    size_t len;          /* how many bytes it covers */
    int line;            /* line number, counted from 1 */
    int closed;          /* TOK_STRING: 1 if the closing " was found */
} Token;

typedef struct {
    const char *p;       /* next character to read */
    int line;
} Lexer;

void lexer_init(Lexer *lx, const char *src);
Token next_token(Lexer *lx);

/* The text of a closed TOK_STRING with its escapes (\n \t \" \\) applied. */
void string_value(const Token *t, Buf *out);

/* Length of the word starting at s, up to a space, ", #, = or end of line.
 * Used to show the whole word in the "unknown word" error. */
size_t word_length(const char *s);

#endif
