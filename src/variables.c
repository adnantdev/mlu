#include <string.h>
#include "variables.h"

char *var_name[MAX_VARS];
int var_is_str[MAX_VARS];   /* 0 = number, 1 = string */
int var_count = 0;

int find_var(const char *name) {
    for (int i = 0; i < var_count; i++)
        if (strcmp(var_name[i], name) == 0) return i;
    return -1;
}
