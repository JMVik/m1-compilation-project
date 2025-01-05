#include "declarations.h"

#include <stddef.h>

#include "../symtab.h"
#include "../error_logger.h"

void declare_variable(const char *id)
{
    const symbol *sym = symtab_get_symbol(id);
    if (sym != NULL)
    {
        error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        return;
    }
    symtab_add_symbol(id, VT_INT);
}

void declare_variable_assign(const char *id, symbol *value)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym != NULL)
    {
        error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        return;
    }

    switch (value->type)
    {
    case VT_TEMP_INT:
    case VT_CONSTANT_INT:
    case VT_INT:
        sym = symtab_add_symbol(id, VT_INT);
        break;
    case VT_TEMP_FLOAT:
    case VT_CONSTANT_FLOAT:
    case VT_FLOAT:
        sym = symtab_add_symbol(id, VT_FLOAT);
        break;
    }

    gencode(current_code, QK_COPY, sym, value, NULL);
}
