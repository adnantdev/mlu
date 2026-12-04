#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "lexer.h"
#include "variables.h"

/* A recursive-descent parser: one function per grammar rule.
 *
 *   program    = { statement newline } ;
 *   statement  = print | assign ;
 *   print      = PRINT expression ;
 *   assign     = NAME "=" expression ;
 *   expression = term { ( "+" | "-" ) term } ;
 *   term       = unary { ( "*" | "/" ) unary } ;
 *   unary      = ( "-" | "+" ) unary | value ;
 *   value      = STRING | NUMBER | NAME | "(" expression ")" ;
 *
 * Each rule calls the one below it, so * and / (in term) bind tighter
 * than + and - (in expression): 2 + 3 * 4 is 2 + (3 * 4).
 *
 * Names are looked up as soon as they are read, so every error (syntax or
 * not) is reported in source order and parsing stops at the first one. */

/* How deep brackets (and - or + in front) may nest. Each level is a few
 * C function calls, so thousands of "(" would use up the C stack. */
#define MAX_DEPTH 200

typedef struct {
    Lexer lx;
    Token tok;   /* the current token */
    int depth;   /* how many parse_unary calls are open */
} Parser;

static void advance(Parser *ps) { ps->tok = next_token(&ps->lx); }

static char *copy_text(const char *s, size_t n) {
    char *c = malloc(n + 1);
    if (!c) { fputs("Error: memory ലഭ്യമല്ല\n", stderr); exit(1); }
    memcpy(c, s, n);
    c[n] = '\0';
    return c;
}

/* A NUMBER token as a node; negative is 1 when a - came just before it.
 * The digits must fit in a C long long. So -9223372036854775808 is an
 * error: C has no literal for it (it would be minus a too-big number). */
static Node *number_node(Token t, int negative) {
    errno = 0;
    long long v = strtoll(t.start, NULL, 10);
    if (errno == ERANGE) {
        fprintf(stderr, "Error: വരി %d: സംഖ്യ വളരെ വലുതാണ് '%s%.*s'\n",
                t.line, negative ? "-" : "", (int)t.len, t.start);
        return NULL;
    }
    Node *n = node_new(NODE_NUMBER, t.line);
    n->number = negative ? -v : v;
    return n;
}

/* Math is for numbers only: "hi" + 5 is an error. */
static int is_number(const Node *n, int line) {
    if (!n->is_text) return 1;
    fprintf(stderr, "Error: വരി %d: + - * / സംഖ്യകൾക്ക് മാത്രം (text-ൽ പറ്റില്ല)\n", line);
    return 0;
}

static Node *parse_expression(Parser *ps);

/* value = STRING | NUMBER | NAME | "(" expression ")" */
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
        n = number_node(t, 0);
        if (!n) return NULL;
    } else if (t.kind == TOK_LPAREN) {
        advance(ps);                              /* past "(" */
        n = parse_expression(ps);
        if (!n) return NULL;
        if (ps->tok.kind != TOK_RPAREN) {
            fprintf(stderr, "Error: വരി %d: ')' വേണം\n", ps->tok.line);
            node_free(n);
            return NULL;
        }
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

static Node *parse_unary_inner(Parser *ps);

/* unary = ( "-" | "+" ) unary | value
 * Counts the nesting: brackets come back here through parse_value. */
static Node *parse_unary(Parser *ps) {
    if (ps->depth >= MAX_DEPTH) {
        fprintf(stderr, "Error: വരി %d: വളരെയധികം ബ്രാക്കറ്റുകൾ\n", ps->tok.line);
        return NULL;
    }
    ps->depth++;
    Node *n = parse_unary_inner(ps);
    ps->depth--;
    return n;
}

/* -25 becomes the number -25 itself; -x becomes a NODE_NEG;
 * +x is just x (it must still be a number). */
static Node *parse_unary_inner(Parser *ps) {
    TokenKind sign = ps->tok.kind;
    if (sign != TOK_MINUS && sign != TOK_PLUS) return parse_value(ps);
    int line = ps->tok.line;
    advance(ps);                                  /* past "-" or "+" */
    if (sign == TOK_MINUS && ps->tok.kind == TOK_NUMBER) {
        Node *n = number_node(ps->tok, 1);
        if (n) advance(ps);
        return n;
    }
    Node *value = parse_unary(ps);
    if (!value) return NULL;
    if (!is_number(value, line)) { node_free(value); return NULL; }
    if (sign == TOK_PLUS) return value;
    Node *n = node_new(NODE_NEG, line);
    n->value = value;
    return n;
}

/* The tree for "left op right". Frees both sides on an error. */
static Node *binary_node(char op, Node *left, Node *right, int line) {
    if (!is_number(left, line) || !is_number(right, line)) {
        node_free(left);
        node_free(right);
        return NULL;
    }
    Node *n = node_new(NODE_BINARY, line);
    n->op = op;
    n->left = left;
    n->right = right;
    return n;
}

/* term = unary { ( "*" | "/" ) unary }
 * A loop, so 8 / 4 / 2 is (8 / 4) / 2: read from the left. */
static Node *parse_term(Parser *ps) {
    Node *left = parse_unary(ps);
    while (left && (ps->tok.kind == TOK_STAR || ps->tok.kind == TOK_SLASH)) {
        char op = ps->tok.kind == TOK_STAR ? '*' : '/';
        int line = ps->tok.line;
        advance(ps);
        Node *right = parse_unary(ps);
        if (!right) { node_free(left); return NULL; }
        left = binary_node(op, left, right, line);
    }
    return left;
}

/* expression = term { ( "+" | "-" ) term } */
static Node *parse_expression(Parser *ps) {
    Node *left = parse_term(ps);
    while (left && (ps->tok.kind == TOK_PLUS || ps->tok.kind == TOK_MINUS)) {
        char op = ps->tok.kind == TOK_PLUS ? '+' : '-';
        int line = ps->tok.line;
        advance(ps);
        Node *right = parse_term(ps);
        if (!right) { node_free(left); return NULL; }
        left = binary_node(op, left, right, line);
    }
    return left;
}

/* After a statement only a comment or the end of the line may follow. */
static int at_line_end(Parser *ps) {
    if (ps->tok.kind == TOK_NEWLINE || ps->tok.kind == TOK_END) return 1;
    fprintf(stderr, "Error: വരി %d: വരിയുടെ അവസാനം അപ്രതീക്ഷിത അക്ഷരങ്ങൾ\n", ps->tok.line);
    return 0;
}

/* print = PRINT expression */
static Node *parse_print(Parser *ps) {
    int line = ps->tok.line;
    advance(ps);                                  /* past the keyword */
    Node *value = parse_expression(ps);
    if (!value) return NULL;
    if (!at_line_end(ps)) { node_free(value); return NULL; }
    Node *n = node_new(NODE_PRINT, line);
    n->value = value;
    return n;
}

/* assign = NAME "=" expression ; the current token is the "=" */
static Node *parse_assign(Parser *ps, Token name_tok) {
    advance(ps);                                  /* past "=" */
    Node *value = parse_expression(ps);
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
    ps.depth = 0;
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
