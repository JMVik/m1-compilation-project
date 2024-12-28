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
void handle_assignment(sym* dest, expr* expr_value);
void handle_simple_assignment(sym* dest, const expr* expr_value);
void handle_complex_assignment(sym* dest, const expr* expr_value, int depth, int reg_offset);

#endif