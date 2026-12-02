#ifndef MLU_VARIABLES_H
#define MLU_VARIABLES_H

#define MAX_VARS 256
extern char *var_name[MAX_VARS];
extern int var_is_str[MAX_VARS];    /* 0 = number, 1 = string */
extern int var_count;

int find_var(const char *name);

#endif
