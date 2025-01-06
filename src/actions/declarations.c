#include "declarations.h"

#include <stddef.h>

#include "../symtab.h"
#include "../error_logger.h"

void declare_variable(const char *id, const bool from_loc)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym != NULL)
    {
        if (sym->has_already_been_declared)
        {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
            return;
        }
        sym->has_already_been_declared = from_loc;
    }
    else
    {
        sym = symtab_add_symbol(id, VT_INT);
        sym->has_already_been_declared = from_loc;
    }

    if (from_loc)
        symtab_func_add_local(current_function, sym);
}

void declare_variable_assign(const char *id, symbol *value, const bool from_loc)
{
    symbol *sym = symtab_get_symbol(id);

    if (sym != NULL)
    {
        if (sym->has_already_been_declared)
        {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
            return;
        }
        gencode(current_code, QK_COPY, sym, value, NULL);
    }
    else
    {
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
    sym->has_already_been_declared = from_loc;

    if (from_loc)
        symtab_func_add_local(current_function, sym);
}
