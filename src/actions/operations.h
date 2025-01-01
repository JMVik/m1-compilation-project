#ifndef ACTIONS_OPERATIONS_H
#define ACTIONS_OPERATIONS_H

#include "../types.h"
#include "../symtab.h"

expr* get_symbol_expr(const char* id);
expr* get_new_int_expr(int value);
expr* get_new_float_expr(float value);
expr* get_new_string_expr(const char* value);
expr* compute_operation(expr* expr1, op_type op, expr* expr2);
expr* compute_unary_minus(expr* expr1);
void compute_binary_operation(expr* expr1, op_type op, expr* expr2, expr* result);
void force_compute_operation(expr* expr1);

void handle_operation(const char* id, op_type op, expr* expr_value);
void handle_assignment_into_var(const sym* dest, expr* expr_value);
void handle_assignment_into_reg_i(const char* reg, const expr* expr_value);
void handle_assignment_into_reg_f(const char* reg, expr* expr_value);

void handle_array_operation(const char* id, op_type op, exprlist* exprlist, expr* expr_value);
void compute_addr_offset_into_reg(const char* reg_addr, const sym* symbol, const exprlist* exprlist);

bool expr_has_only_var_which_are_declared_with_value(const expr* expr_value);

#endif