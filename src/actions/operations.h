#ifndef ACTIONS_OPERATIONS_H
#define ACTIONS_OPERATIONS_H

#include "../types.h"
#include "../symtab.h"

expr get_symbol_var(const char* id);
void get_expr_value(expr expr, char** type, char** value);
expr* compute_operation(expr expr1, const char* op, expr expr2);
expr* handle_unary_minus(expr expr1);
bool check_types_compatibility(char* type1, char* type2);
void handle_operation(const char* id, const char* op, expr* value);
void handle_assignment(sym* dest, const expr* src);

#endif