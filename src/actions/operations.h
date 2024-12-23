#ifndef ACTIONS_OPERATIONS_H
#define ACTIONS_OPERATIONS_H

#include "../types.h"
#include "../symtab.h"

expr operations_get_symbol(const char* id);
void operations_get_expr_value(expr expr, char** type, char** value);
expr* operations_compute_operation(expr expr1, const char* op, expr expr2);
expr* operations_handle_unary_minus(expr expr1);
bool operations_check_types_compatibility(char* type1, char* type2);
void operations_handle_operation(const char* id, const char* op, expr* value);
void operations_handle_assignment(sym* dest, const expr* src);

#endif