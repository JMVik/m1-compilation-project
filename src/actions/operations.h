#ifndef ACTIONS_OPERATIONS_H
#define ACTIONS_OPERATIONS_H

#include "../types.h"
#include "../symtab.h"

expr* get_symbol_expr(const char* id);
expr* compute_operation(expr* expr1, op_type op, expr* expr2);
expr* compute_unary_minus(expr* expr1);
void handle_operation(const char* id, op_type op, expr* expr_value);
void handle_assignment(sym* dest, expr* src);

#endif