#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

Node *node_new(NodeKind kind, int line) {
    Node *n = calloc(1, sizeof *n);
    if (!n) { fputs("Error: memory ലഭ്യമല്ല\n", stderr); exit(1); }
    n->kind = kind;
    n->line = line;
    return n;
}

void node_free(Node *n) {
    while (n) {                 /* a loop, not recursion: programs can be long */
        Node *next = n->next;
        node_free(n->left);
        node_free(n->right);
        node_free(n->value);
        free(n->text);
        free(n);
        n = next;
    }
}
