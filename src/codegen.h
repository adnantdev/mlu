#ifndef MLU_CODEGEN_H
#define MLU_CODEGEN_H
#include "ast.h"
#include "buffer.h"

void emit_c_string(Buf *b, const char *s);
int gen_program(const Node *program, Buf *body);   /* returns 1 if math is used */
int write_c(const char *cpath, const Buf *body, int math);

#endif
