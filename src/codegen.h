#ifndef MLU_CODEGEN_H
#define MLU_CODEGEN_H
#include "buffer.h"

void emit_c_string(Buf *b, const char *s);
int write_c(const char *capth, const Buf *body);

#endif