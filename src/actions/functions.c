#include "functions.h"

#include "../symtab.h"

void declare_function(const char *id)
{
    symtab_add_symbol(id, VT_FUNCTION);
}