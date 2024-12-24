#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "actions.h"
#include "actions/declarations.h"
#include "actions/operations.h"
#include "actions/io.h"
#include "actions/functions.h"

void declare_symbol(const char* id, enum type sym_type, const expr* value) {
    declarations_declare_symbol(id, sym_type, value);
}

expr get_symbol_var(const char* id) {
    return operations_get_symbol(id);
}

void handle_operation(const char* id, const char* op, expr* value) {
    operations_handle_operation(id, op, value);
}

void handle_assignment(sym* dest, const expr* src) {
    operations_handle_assignment(dest, src);
}

expr* compute_operation(expr expr1, const char* op, expr expr2) {
    return operations_compute_operation(expr1, op, expr2);
}

bool check_types_compatibility(char* type1, char* type2) {
    return operations_check_types_compatibility(type1, type2);
}

expr* handle_unary_minus(expr expr1) {
    return operations_handle_unary_minus(expr1);
}

void printstr(char* str) {
    io_printstr(str);
}

void printid(char* id) {
    io_printid(id);
}

void begin_function_declaration(const char* name) {
    functions_begin_function_declaration(name);
}

void end_function_declaration() {
    functions_end_function_declaration();
}

expr get_symbol_func(const char* id) {
    return functions_get_symbol(id);
}

void handle_func_call(const expr *expr) {
    functions_handle_func_call(expr);
}