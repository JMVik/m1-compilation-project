#ifndef ACTIONS_H
#define ACTIONS_H

#include <stdbool.h>

#include "types.h"
#include "symtab.h"
#include "mips.h"

void declare_symbol(const char* id, enum type sym_type, const expr* value);

expr get_symbol_var(const char* id);
expr* compute_operation(expr expr1, const char* op, expr expr2);
bool check_types_compatibility(char* type1, char* type2);
expr* handle_unary_minus(expr expr1);

void handle_operation(const char* id, const char* op, expr* value);
void handle_assignment(sym* dest, const expr* src);

void printstr(char* str);
void printid(char* id);

void begin_function_declaration(const char* name);
void end_function_declaration();
expr get_symbol_func(const char* id);
void handle_func_call(const expr* expr);

#endif // ACTIONS_H