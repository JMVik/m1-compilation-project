#ifndef ACTIONS_DECLARATIONS_H
#define ACTIONS_DECLARATIONS_H

#include "../symtab.h"

void declare_variable(const char *id, bool from_loc);
void declare_variable_assign(const char *id, symbol *value, bool from_loc);

#endif // ACTIONS_DECLARATIONS_H