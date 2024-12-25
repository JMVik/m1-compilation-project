#ifndef ACTIONS_DECLARATIONS_H
#define ACTIONS_DECLARATIONS_H

#include "../types.h"
#include "../symtab.h"

void declare_symbol(const char* id, var_type sym_type, const expr* value);

#endif