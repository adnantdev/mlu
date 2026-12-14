/*
 * MLU - Malayalam programming language compiler, written in C.
 *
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
 *     name = "Adnant"   # variables: text or whole numbers
 *     എഴുതുക name
 *     എഴുതുക 2 + 3 * 4  # math on whole numbers: + - * / ( )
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

#define MLU_VERSION "0.2.0"

#ifdef _WIN32
#define CC "gcc"
#else
#define CC "cc"
#endif
#include "buffer.h"
#include "source.h"
#include "compiler.h"
#include "codegen.h"

static void usage(void) {
    fputs("Usage: mlu file.mlu            (compile and run)\n"
          "       mlu file.mlu --build   (make an executable)\n"
          "       mlu file.mlu -o name   (make an executable named name)\n"
          "       mlu file.mlu --emit-c  (only write the C file)\n"
          "       mlu --version | --help\n", stderr);
}

/* Writes the C file, then frees the C code: nothing needs it after this. */
static int write_c_free(const char *cpath, Buf *body, int math) {
    int err = write_c(cpath, body, math);
    free(body->data);
    body->data = NULL;
    return err;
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
    int math = 0;
    if (compile_source(src, &body, &math) != 0) { free(src); free(body.data); return 1; }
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
        if (write_c_free(cpath, &body, math)) return 1;
        printf("Wrote %s\n", cpath);
        return 0;
    }

    if (build) {
        snprintf(cpath, sizeof cpath, "%s.c", base);
        if (output) snprintf(exe, sizeof exe, "%s", output);
        else snprintf(exe, sizeof exe, "%s%s", base, exe_ext);
        if (write_c_free(cpath, &body, math)) return 1;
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
    if (write_c_free(cpath, &body, math)) return 1;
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
