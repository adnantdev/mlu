#ifndef MLU_PARSER_H
#define MLU_PARSER_H
#include "ast.h"

/* Reads the whole program into a syntax tree.
 * Returns 0 and sets *out (NULL for an empty program), or prints a
 * Malayalam error with the line number and returns 1. */
int parse_program(const char *src, Node **out);

#endif
