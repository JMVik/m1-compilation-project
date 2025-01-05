#include "operations.h"

#include <stddef.h>

#include "../error_logger.h"

void handle_assign(const char *id, op_type op, symbol *value)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }
    gencode(current_code, QK_COPY, sym, value, NULL);
}
