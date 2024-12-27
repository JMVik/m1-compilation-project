#ifndef ACTIONS_FUNCTIONS_H
#define ACTIONS_FUNCTIONS_H

#include "../types.h"
#include "../symtab.h"

void begin_function_declaration(const char* name);
void end_function_declaration();

expr get_symbol_func(const char* id);
void handle_func_call(const char* id);

void function_define_arguments(arglist* args, args_type type);
void declare_function_arguments();

void end_program_declaration();

#endif