#ifndef ACTIONS_DECLARATIONS_H
#define ACTIONS_DECLARATIONS_H

#include "../types.h"
#include "../symtab.h"

void declare_symbol(const char* id, var_type sym_type, bool from_loc);
void declare_symbol_with_value(const char* id, expr* expr_value);
void declare_array(const char* id, dimlist* dimlist, bool from_loc);

#endif