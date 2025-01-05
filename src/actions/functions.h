#ifndef ACTIONS_FUNCTIONS_H
#define ACTIONS_FUNCTIONS_H

#include "../symtab.h"

void declare_function(const char *id);
void end_declare_function(void);
void start_declare_iteration(void);
void declare_expr_start_iteration(void);
void declare_iteration(const char *id, symbol *s1, symbol *s2);

#endif // ACTIONS_FUNCTIONS_H