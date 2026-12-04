#include "compiler.h"
#include "ast.h"
#include "codegen.h"
#include "parser.h"

/* source -> syntax tree -> C statements.
 * Returns 0 on success, 1 on error (the message is already printed). */
int compile_source(const char *src, Buf *body, int *math) {
    Node *program;
    if (parse_program(src, &program) != 0) return 1;
    *math = gen_program(program, body);
    node_free(program);
    return 0;
}
