#ifndef ACTIONS_FUNCTIONS_H
#define ACTIONS_FUNCTIONS_H

#include "../types.h"

void begin_function_declaration(const char* name);
void end_function_declaration();

expr get_symbol_func(const char* id);
void handle_func_call(const expr* expr);

#endif