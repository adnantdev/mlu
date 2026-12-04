#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compiler.h"
#include "codegen.h"
#include "keywords.h"
#include "variables.h"

static int is_space(char c) { return c == ' ' || c == '\t' || c == '\r'; }

static int is_name_start(unsigned char c) {
    return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80;
}
static int is_name_char(unsigned char c) {
    return is_name_start(c) || (c >= '0' && c <= '9');
}

/* After a statement only spaces or a # comment may follow. */
static int at_line_end(char *q, int lineno) {
    while (is_space(*q)) q++;
    if (*q != '\0' && *q != '#') {
        fprintf(stderr, "Error: വരി %d: വരിയുടെ അവസാനം അപ്രതീക്ഷിത അക്ഷരങ്ങൾ\n", lineno);
        return 0;
    }
    return 1;
}

/* Reads one value at *pp: "string", whole number, or variable name.
 * Returns 0 = number, 1 = string, -1 = error (message already printed).
 * `expr` receives the C expression. *pp moves past the value. */
static int parse_value(char **pp, Buf *expr, int lineno) {
    char *q = *pp;
    while (is_space(*q)) q++;

    if (*q == '"') {                                   /* string */
        q++;
        Buf str = {0};
        buf_str(&str, "");
        while (*q && *q != '"') {
            if (*q == '\\' && q[1]) {
                q++;
                char c = *q;
                if (c == 'n') c = '\n';
                else if (c == 't') c = '\t';
                buf_ch(&str, c);
            } else {
                buf_ch(&str, *q);
            }
            q++;
        }
        if (*q != '"') {
            fprintf(stderr, "Error: വരി %d: string അവസാനിപ്പിച്ചിട്ടില്ല (missing closing \")\n", lineno);
            free(str.data);
            return -1;
        }
        q++;
        emit_c_string(expr, str.data);
        free(str.data);
        *pp = q;
        return 1;
    }

    if ((*q >= '0' && *q <= '9') || (*q == '-' && q[1] >= '0' && q[1] <= '9')) {   /* number */
        char *start = q;
        if (*q == '-') q++;
        while (*q >= '0' && *q <= '9') q++;
        /* must fit in a C long long; LLONG_MIN is left out because C has
         * no literal for it (-9223372036854775808LL is minus a too-big number) */
        errno = 0;
        long long n = strtoll(start, NULL, 10);
        if (errno == ERANGE || n == LLONG_MIN) {
            fprintf(stderr, "Error: വരി %d: സംഖ്യ വളരെ വലുതാണ് '%.*s'\n",
                    lineno, (int)(q - start), start);
            return -1;
        }
        /* write the value, not the source text: in C a leading 0 means
         * octal, so "010" would print 8 and "09" would not compile */
        char num[32];
        snprintf(num, sizeof num, "%lldLL", n);
        buf_str(expr, num);
        *pp = q;
        return 0;
    }

    if (is_name_start((unsigned char)*q)) {            /* variable */
        char *start = q;
        while (is_name_char((unsigned char)*q)) q++;
        size_t n = (size_t)(q - start);
        char *name = malloc(n + 1);
        memcpy(name, start, n);
        name[n] = '\0';
        int v = find_var(name);
        if (v < 0) {
            fprintf(stderr, "Error: വരി %d: അറിയാത്ത വേരിയബിൾ '%s'\n", lineno, name);
            free(name);
            return -1;
        }
        free(name);
        char tmp[32];
        snprintf(tmp, sizeof tmp, "v%d", v);
        buf_str(expr, tmp);
        *pp = q;
        return var_is_str[v];
    }

    fprintf(stderr, "Error: വരി %d: വില വേണം (\"text\", സംഖ്യ, അല്ലെങ്കിൽ വേരിയബിൾ)\n", lineno);
    return -1;
}

/* Returns 0 on success, 1 on error. Appends C statements to `body`. */
int compile_source(const char *src, Buf *body) {
    int lineno = 0;
    const char *p = src;
    while (*p) {
        lineno++;
        const char *eol = strchr(p, '\n');
        size_t linelen = eol ? (size_t)(eol - p) : strlen(p);
        char *line = malloc(linelen + 1);
        memcpy(line, p, linelen);
        line[linelen] = '\0';
        p += linelen + (eol ? 1 : 0);

        char *q = line;
        while (is_space(*q)) q++;
        if (*q == '\0' || *q == '#') { free(line); continue; }

        /* first word: the print keyword or a variable name */
        char *w = q;
        while (*q && !is_space(*q) && *q != '"' && *q != '#' && *q != '=') q++;
        size_t wn = (size_t)(q - w);
        char *word = malloc(wn + 1);
        memcpy(word, w, wn);
        word[wn] = '\0';

        Buf expr = {0};
        buf_str(&expr, "");
        int bad = 1;                       /* becomes 0 when the line is valid */

        if (strcmp(word, KW_PRINT) == 0 || strcmp(word, KW_PRINT_EN) == 0) {
            /* print VALUE */
            int t = parse_value(&q, &expr, lineno);
            if (t >= 0 && at_line_end(q, lineno)) {
                buf_str(body, t ? "    printf(\"%s\\n\", " : "    printf(\"%lld\\n\", ");
                buf_str(body, expr.data);
                buf_str(body, ");\n");
                bad = 0;
            }
        } else {
            /* NAME = VALUE */
            while (is_space(*q)) q++;
            int valid_name = is_name_start((unsigned char)word[0]);
            for (char *c = word; *c; c++)
                if (!is_name_char((unsigned char)*c)) valid_name = 0;

            if (*q != '=' || !valid_name) {
                fprintf(stderr, "Error: വരി %d: അറിയാത്ത വാക്ക് '%s'\n", lineno, word);
            } else {
                q++;
                int t = parse_value(&q, &expr, lineno);
                if (t >= 0 && at_line_end(q, lineno)) {
                    int v = find_var(word);
                    char head[64] = "";
                    if (v < 0 && var_count >= MAX_VARS) {
                        fprintf(stderr, "Error: വരി %d: വളരെയധികം വേരിയബിളുകൾ\n", lineno);
                    } else if (v < 0) {                       /* first time: declare */
                        v = var_count++;
                        var_name[v] = malloc(strlen(word) + 1);
                        strcpy(var_name[v], word);
                        var_is_str[v] = t;
                        snprintf(head, sizeof head, "    %s v%d = ", t ? "const char *" : "long long", v);
                    } else if (var_is_str[v] != t) {
                        fprintf(stderr, "Error: വരി %d: '%s' ന്റെ തരം (സംഖ്യ / text) മാറ്റാൻ പറ്റില്ല\n", lineno, word);
                    } else {                                  /* assign again */
                        snprintf(head, sizeof head, "    v%d = ", v);
                    }
                    if (head[0]) {
                        buf_str(body, head);
                        buf_str(body, expr.data);
                        buf_str(body, ";\n");
                        bad = 0;
                    }
                }
            }
        }

        free(expr.data);
        free(word);
        free(line);
        if (bad) return 1;
    }
    return 0;
}