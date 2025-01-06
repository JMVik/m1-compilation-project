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
    switch (op)
    {
    case OP_EQUAL:
        gencode(current_code, QK_COPY, sym, value, NULL);
        break;
    case OP_PLUS: // id += value <=> id = id + value
        gencode(current_code, QK_PLUS, sym, sym, value);
        break;
    case OP_MINUS: // id -= value <=> id = id - value
        gencode(current_code, QK_MINUS, sym, sym, value);
        break;
    case OP_MULT: // id *= value <=> id = id * value
        gencode(current_code, QK_MULT, sym, sym, value);
        break;
    case OP_DIV: // id /= value <=> id = id / value
        gencode(current_code, QK_DIV, sym, sym, value);
        break;
    case OP_MOD: // id %= value <=> id = id % value
        gencode(current_code, QK_MOD, sym, sym, value);
        break;
    }
}
