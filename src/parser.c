#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "lexer.h"
#include "variables.h"

/* A recursive-descent parser: one function per grammar rule.
 *
 *   program   = { statement newline } ;
 *   statement = print | assign ;
 *   print     = PRINT value ;
 *   assign    = NAME "=" value ;
 *   value     = STRING | NUMBER | NAME ;
 *
 * Names are looked up as soon as they are read, so every error (syntax or
 * not) is reported in source order and parsing stops at the first one. */

typedef struct {
    Lexer lx;
    Token tok;   /* the current token */
} Parser;

static void advance(Parser *ps) { ps->tok = next_token(&ps->lx); }

static char *copy_text(const char *s, size_t n) {
    char *c = malloc(n + 1);
    if (!c) { fputs("Error: memory ലഭ്യമല്ല\n", stderr); exit(1); }
    memcpy(c, s, n);
    c[n] = '\0';
    return c;
}

/* value = STRING | NUMBER | NAME */
static Node *parse_value(Parser *ps) {
    Token t = ps->tok;
    Node *n;

    if (t.kind == TOK_STRING) {
        if (!t.closed) {
            fprintf(stderr, "Error: വരി %d: string അവസാനിപ്പിച്ചിട്ടില്ല (missing closing \")\n", t.line);
            return NULL;
        }
        Buf text = {0};
        buf_str(&text, "");
        string_value(&t, &text);
        n = node_new(NODE_STRING, t.line);
        n->is_text = 1;
        n->text = text.data;
    } else if (t.kind == TOK_NUMBER) {
        /* must fit in a C long long; LLONG_MIN is left out because C has
         * no literal for it (-9223372036854775808LL is minus a too-big number) */
        errno = 0;
        long long v = strtoll(t.start, NULL, 10);
        if (errno == ERANGE || v == LLONG_MIN) {
            fprintf(stderr, "Error: വരി %d: സംഖ്യ വളരെ വലുതാണ് '%.*s'\n", t.line, (int)t.len, t.start);
            return NULL;
        }
        n = node_new(NODE_NUMBER, t.line);
        n->number = v;
    } else if (t.kind == TOK_NAME || t.kind == TOK_PRINT) {
        char *name = copy_text(t.start, t.len);
        int v = find_var(name);
        if (v < 0) {
            fprintf(stderr, "Error: വരി %d: അറിയാത്ത വേരിയബിൾ '%s'\n", t.line, name);
            free(name);
            return NULL;
        }
        free(name);
        n = node_new(NODE_VAR, t.line);
        n->var = v;
        n->is_text = var_is_str[v];
    } else {
        fprintf(stderr, "Error: വരി %d: വില വേണം (\"text\", സംഖ്യ, അല്ലെങ്കിൽ വേരിയബിൾ)\n", t.line);
        return NULL;
    }
    advance(ps);
    return n;
}

/* After a statement only a comment or the end of the line may follow. */
static int at_line_end(Parser *ps) {
    if (ps->tok.kind == TOK_NEWLINE || ps->tok.kind == TOK_END) return 1;
    fprintf(stderr, "Error: വരി %d: വരിയുടെ അവസാനം അപ്രതീക്ഷിത അക്ഷരങ്ങൾ\n", ps->tok.line);
    return 0;
}

/* print = PRINT value */
static Node *parse_print(Parser *ps) {
    int line = ps->tok.line;
    advance(ps);                                  /* past the keyword */
    Node *value = parse_value(ps);
    if (!value) return NULL;
    if (!at_line_end(ps)) { node_free(value); return NULL; }
    Node *n = node_new(NODE_PRINT, line);
    n->value = value;
    return n;
}

/* assign = NAME "=" value ; the current token is the "=" */
static Node *parse_assign(Parser *ps, Token name_tok) {
    advance(ps);                                  /* past "=" */
    Node *value = parse_value(ps);
    if (!value) return NULL;
    if (!at_line_end(ps)) { node_free(value); return NULL; }

    char *name = copy_text(name_tok.start, name_tok.len);
    int v = find_var(name);
    int declare = 0;
    if (v < 0 && var_count >= MAX_VARS) {
        fprintf(stderr, "Error: വരി %d: വളരെയധികം വേരിയബിളുകൾ\n", name_tok.line);
    } else if (v < 0) {                           /* first time: declare */
        v = var_count++;
        var_name[v] = name;                       /* the table keeps the name */
        var_is_str[v] = value->is_text;
        name = NULL;
        declare = 1;
    } else if (var_is_str[v] != value->is_text) {
        fprintf(stderr, "Error: വരി %d: '%s' ന്റെ തരം (സംഖ്യ / text) മാറ്റാൻ പറ്റില്ല\n", name_tok.line, name);
        v = -1;
    }
    free(name);
    if (v < 0) { node_free(value); return NULL; }

    Node *n = node_new(NODE_ASSIGN, name_tok.line);
    n->var = v;
    n->declare = declare;
    n->is_text = value->is_text;
    n->value = value;
    return n;
}

/* statement = print | assign */
static Node *parse_statement(Parser *ps) {
    Token first = ps->tok;
    if (first.kind == TOK_PRINT) return parse_print(ps);
    if (first.kind == TOK_NAME) {
        advance(ps);
        if (ps->tok.kind == TOK_EQUALS) return parse_assign(ps, first);
    }
    fprintf(stderr, "Error: വരി %d: അറിയാത്ത വാക്ക് '%.*s'\n",
            first.line, (int)word_length(first.start), first.start);
    return NULL;
}

/* program = { statement newline } */
int parse_program(const char *src, Node **out) {
    Parser ps;
    lexer_init(&ps.lx, src);
    advance(&ps);

    Node *head = NULL, **tail = &head;
    for (;;) {
        while (ps.tok.kind == TOK_NEWLINE) advance(&ps);   /* blank lines, comments */
        if (ps.tok.kind == TOK_END) break;
        Node *s = parse_statement(&ps);
        if (!s) { node_free(head); *out = NULL; return 1; }
        *tail = s;
        tail = &s->next;
    }
    *out = head;
    return 0;
}
