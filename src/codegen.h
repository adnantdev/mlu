#ifndef MLU_CODEGEN_H
#define MLU_CODEGEN_H
#include "ast.h"
#include "buffer.h"

void emit_c_string(Buf *b, const char *s);
void gen_program(const Node *program, Buf *body);
int write_c(const char *cpath, const Buf *body);

#endif
