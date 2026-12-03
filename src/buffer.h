#ifndef MLU_BUFFER_H
#define MLU_BUFFER_H
#include <stddef.h>

typedef struct { char *data; size_t len, cap; } Buf;

void buf_add(Buf *b, const char *s, size_t n);
void buf_str(Buf *b, const char *s);
void buf_ch(Buf *b, char c);

#endif
