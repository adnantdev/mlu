#ifndef MLU_COMPILER_H
#define MLU_COMPILER_H
#include "buffer.h"

/* *math is set to 1 if the C needs the math helpers (pass it to write_c). */
int compile_source(const char *src, Buf *body, int *math);

#endif
