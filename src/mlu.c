/*
 * MLU v0.1 - Malayalam programming language compiler, written in C.
 *
 * Build the compiler once:   clang mlu.c -o mlu      (or gcc)
 *
 * Use it like python:
 *     mlu hello.mlu            compile + run immediately
 *     mlu hello.mlu --build    make a standalone executable ./hello
 *     mlu hello.mlu -o app     make an executable named app
 *     mlu hello.mlu --emit-c   only write hello.c
 *
 * Language:
 *     എഴുതുക "text"     # print text on the terminal
 *     print "text"      # same thing, English keyword
 *     # comment
 *
 * The compiler translates .mlu -> C, then calls the system C compiler.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <process.h>
#define GETPID _getpid
#else
#include <unistd.h>
#define GETPID getpid
#endif

#define MLU_VERSION "0.1.1"

#ifdef _WIN32
#define CC "gcc"
#else
#define CC "cc"
#endif

/* എഴുതുക as UTF-8 bytes */
static const char KW_PRINT_EN[] = "print";   /* English alias */
static const char KW_PRINT[] =
    "\xE0\xB4\x8E\xE0\xB4\xB4\xE0\xB5\x81\xE0\xB4\xA4\xE0\xB5\x81\xE0\xB4\x95";

/* ---------- growable string buffer ---------- */
typedef struct { char *data; size_t len, cap; } Buf;

static void buf_add(Buf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        b->cap = (b->len + n + 1) * 2;
        b->data = realloc(b->data, b->cap);
        if (!b->data) { fputs("Error: memory ലഭ്യമല്ല\n", stderr); exit(1); }
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}
static void buf_str(Buf *b, const char *s) { buf_add(b, s, strlen(s)); }
static void buf_ch(Buf *b, char c) { buf_add(b, &c, 1); }

/* ---------- read file + normalize Malayalam ---------- */
static char *read_file(const char *path) {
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
static char *normalize(char *src) {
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

/* ---------- code generation helper: C-escape a string ---------- */
static void emit_c_string(Buf *b, const char *s) {
    buf_ch(b, '"');
    for (; *s; s++) {
        switch (*s) {
            case '\n': buf_str(b, "\\n"); break;
            case '\t': buf_str(b, "\\t"); break;
            case '\r': buf_str(b, "\\r"); break;
            case '"':  buf_str(b, "\\\""); break;
            case '\\': buf_str(b, "\\\\"); break;
            default:   buf_ch(b, *s);
        }
    }
    buf_ch(b, '"');
}

/* ---------- lexer + parser + code generator ---------- */
static int is_space(char c) { return c == ' ' || c == '\t' || c == '\r'; }

/* Returns 0 on success, 1 on error. Appends C statements to `body`. */
static int compile_source(const char *src, Buf *body) {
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

        /* keyword */
        char *w = q;
        while (*q && !is_space(*q) && *q != '"' && *q != '#') q++;
        char saved = *q;
        *q = '\0';
        if (strcmp(w, KW_PRINT) != 0 && strcmp(w, KW_PRINT_EN) != 0) {
            fprintf(stderr, "Error: വരി %d: അറിയാത്ത വാക്ക് '%s'\n", lineno, w);
            free(line);
            return 1;
        }
        *q = saved;

        /* string argument */
        while (is_space(*q)) q++;
        if (*q != '"') {
            fprintf(stderr, "Error: വരി %d: എഴുതുക / print ന് ശേഷം \"text\" വേണം\n", lineno);
            free(line);
            return 1;
        }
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
            free(str.data); free(line);
            return 1;
        }
        q++;
        while (is_space(*q)) q++;
        if (*q != '\0' && *q != '#') {
            fprintf(stderr, "Error: വരി %d: വരിയുടെ അവസാനം അപ്രതീക്ഷിത അക്ഷരങ്ങൾ\n", lineno);
            free(str.data); free(line);
            return 1;
        }

        buf_str(body, "    printf(\"%s\\n\", ");
        emit_c_string(body, str.data);
        buf_str(body, ");\n");
        free(str.data);
        free(line);
    }
    return 0;
}

/* ---------- main ---------- */
static void usage(void) {
    fputs("Usage: mlu file.mlu            (compile and run)\n"
          "       mlu file.mlu --build   (make an executable)\n"
          "       mlu file.mlu -o name   (make an executable named name)\n"
          "       mlu file.mlu --emit-c  (only write the C file)\n"
          "       mlu --version | --help\n", stderr);
}

static int write_c(const char *cpath, const Buf *body) {
    FILE *f = fopen(cpath, "wb");
    if (!f) { fprintf(stderr, "Error: %s എഴുതാനായില്ല\n", cpath); return 1; }
    fputs("/* generated by mlu */\n#include <stdio.h>\n", f);
    fputs("#ifdef _WIN32\n#include <windows.h>\n#endif\n", f);
    fputs("int main(void) {\n", f);
    fputs("#ifdef _WIN32\n    SetConsoleOutputCP(65001);\n#endif\n", f);
    fputs(body->data, f);
    fputs("    return 0;\n}\n", f);
    fclose(f);
    return 0;
}

int main(int argc, char **argv) {
    const char *input = NULL, *output = NULL;
    int emit_only = 0, build = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-v") == 0) {
            printf("mlu %s\n", MLU_VERSION);
            return 0;
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) { usage(); return 0; }
        else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) { output = argv[++i]; build = 1; }
        else if (strcmp(argv[i], "--build") == 0) build = 1;
        else if (strcmp(argv[i], "--emit-c") == 0) emit_only = 1;
        else if (!input) input = argv[i];
        else { usage(); return 1; }
    }
    if (!input) { usage(); return 1; }

    size_t il = strlen(input);
    if (il < 5 || strcmp(input + il - 4, ".mlu") != 0) {
        fputs("Error: file must have .mlu extension\n", stderr);
        return 1;
    }

    char *raw = read_file(input);
    if (!raw) { fprintf(stderr, "Error: '%s' കണ്ടെത്താനായില്ല\n", input); return 1; }
    char *src = normalize(raw);
    free(raw);

    Buf body = {0};
    buf_str(&body, "");
    if (compile_source(src, &body) != 0) { free(src); return 1; }
    free(src);

    char base[1024];
    snprintf(base, sizeof base, "%.*s", (int)(il - 4), input);

    const char *exe_ext =
#ifdef _WIN32
        ".exe";
#else
        "";
#endif

    char cpath[1100], exe[1100], cmd[4400];

    if (emit_only) {
        snprintf(cpath, sizeof cpath, "%s.c", base);
        if (write_c(cpath, &body)) return 1;
        printf("Wrote %s\n", cpath);
        return 0;
    }

    if (build) {
        snprintf(cpath, sizeof cpath, "%s.c", base);
        if (output) snprintf(exe, sizeof exe, "%s", output);
        else snprintf(exe, sizeof exe, "%s%s", base, exe_ext);
        if (write_c(cpath, &body)) return 1;
        snprintf(cmd, sizeof cmd, "%s \"%s\" -o \"%s\"", CC, cpath, exe);
        int rc = system(cmd);
        remove(cpath);
        if (rc != 0) {
            fputs("Error: C compiler പരാജയപ്പെട്ടു (clang/gcc install ചെയ്തിട്ടുണ്ടോ?)\n", stderr);
            return 1;
        }
        printf("Built %s\n", exe);
        return 0;
    }

    /* default: compile to a temp executable, run it, clean up */
    const char *tmp = getenv("TMPDIR");
#ifdef _WIN32
    if (!tmp) tmp = getenv("TEMP");
#endif
    if (!tmp) tmp = "/tmp";
    int pid = (int)GETPID();
    snprintf(cpath, sizeof cpath, "%s/mlu_%d.c", tmp, pid);
    snprintf(exe, sizeof exe, "%s/mlu_%d%s", tmp, pid, exe_ext);
    if (write_c(cpath, &body)) return 1;
    snprintf(cmd, sizeof cmd, "%s \"%s\" -o \"%s\"", CC, cpath, exe);
    int rc = system(cmd);
    remove(cpath);
    if (rc != 0) {
        fputs("Error: C compiler പരാജയപ്പെട്ടു (clang/gcc install ചെയ്തിട്ടുണ്ടോ?)\n", stderr);
        return 1;
    }
    snprintf(cmd, sizeof cmd, "\"%s\"", exe);
    rc = system(cmd);
    remove(exe);
    return rc == 0 ? 0 : 1;
}