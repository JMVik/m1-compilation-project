#ifndef ACTIONS_FUNCTIONS_H
#define ACTIONS_FUNCTIONS_H

#include "../types.h"

void functions_begin_function_declaration(const char* name);
void functions_end_function_declaration();

expr functions_get_symbol(const char* id);
void functions_handle_func_call(const expr* expr);

#endif