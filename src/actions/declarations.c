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
