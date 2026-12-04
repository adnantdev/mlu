#ifndef MLU_AST_H
#define MLU_AST_H

/* The syntax tree. The parser builds it and the code generator walks it.
 * A program is a list of statements linked by `next`; a statement points
 * to its value. New features (math, if, loops) become new node kinds. */

typedef enum {
    NODE_NUMBER,   /* 25          number            */
    NODE_STRING,   /* "text"      text              */
    NODE_VAR,      /* name        var               */
    NODE_PRINT,    /* print X     value             */
    NODE_ASSIGN    /* name = X    var, declare, value */
} NodeKind;

typedef struct Node {
    NodeKind kind;
    int line;
    int is_text;          /* values: 1 = text, 0 = number */
    long long number;     /* NODE_NUMBER */
    char *text;           /* NODE_STRING: the text, escapes applied */
    int var;              /* NODE_VAR, NODE_ASSIGN: index in the variable table */
    int declare;          /* NODE_ASSIGN: 1 the first time the variable is set */
    struct Node *value;   /* NODE_PRINT, NODE_ASSIGN: the value */
    struct Node *next;    /* the next statement */
} Node;

Node *node_new(NodeKind kind, int line);
void node_free(Node *n);   /* frees n and every statement after it */

#endif
