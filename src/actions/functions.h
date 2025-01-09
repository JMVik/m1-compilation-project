#ifndef ACTIONS_FUNCTIONS_H
#define ACTIONS_FUNCTIONS_H

#include "../symtab.h"
#include <stdbool.h>

void declare_function(const char *id);
void end_declare_locales(void);
void end_declare_function(void);
void start_declare_iteration(void);
void declare_expr_start_iteration(void);
void declare_iteration(const char *id, symbol *s1, symbol *s2);

void declare_condition(symbol *left, cmp_type cmp, symbol *right);
void start_cond_true(void);
void finish_cond_true(bool bloc_instr_empty);
void start_cond_false(void);
void finish_cond_false(bool bloc_instr_empty);

void select_arglist_type(args_type type);
void declare_argument(const char *id);
void call_function(const char *id);
symbol* func_get_first_out_or_inout(const symbol *func);

void end_program_declaration(void);

#endif // ACTIONS_FUNCTIONS_H