#ifndef ACTIONS_EXPRESSIONS_H
#define ACTIONS_EXPRESSIONS_H

#include "../symtab.h"

symbol *expr_var_new(const char *id);
symbol *expr_int_new(int ival);
symbol *expr_float_new(float fval);
symbol *expr_op_new(symbol *left, op_type op, symbol *right);
symbol *expr_temp_new(var_type type);

#endif // ACTIONS_EXPRESSIONS_H