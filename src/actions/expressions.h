#ifndef ACTIONS_EXPRESSIONS_H
#define ACTIONS_EXPRESSIONS_H

#include "../symtab.h"

symbol *expr_str_new(const char *str);
symbol *expr_var_new(const char *id);
symbol *expr_int_new(int ival);
symbol *expr_int_force_new(int ival);
symbol *expr_float_new(float fval);
symbol *expr_float_force_new(float fval);
symbol *expr_op_new(symbol *left, op_type op, symbol *right);
symbol *expr_temp_new(var_type type);
symbol *handle_expr_function(symbol* left, op_type op, symbol* right);

void start_expr_par(void);
symbol *end_expr_par(symbol* sym);

void delete_useless_symbols(void);

extern bool future_exprs_outside_loc;
extern int last_expr_quad_index;
extern int expr_calls_bytes_counter_restore;
extern int expr_calls_bytes_counter_reserve;
extern int bytes_needed_for_expr_calls_without_par;

#endif // ACTIONS_EXPRESSIONS_H