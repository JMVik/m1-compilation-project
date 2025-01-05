#include "expressions.h"

#include <stddef.h>
#include <stdio.h>

#include "../error_logger.h"

#define BUFFER_STR_SIZE 32
#define CONSTANT_FORMAT "__const%d"

int constant_counter = 1;

symbol *expr_var_new(const char *id)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return NULL;
    }
    return sym;
}

symbol *expr_int_new(const int ival)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), CONSTANT_FORMAT, constant_counter++);
    symbol *sym = symtab_add_symbol(buffer_name, VT_CONSTANT_INT);
    sym->info.var.value.ival = ival;
    return sym;
}

symbol *expr_float_new(const float fval)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), CONSTANT_FORMAT, constant_counter++);
    symbol *sym = symtab_add_symbol(buffer_name, VT_CONSTANT_FLOAT);
    sym->info.var.value.fval = fval;
    return sym;
}

symbol *expr_op_new(symbol *left, const op_type op, symbol *right)
{
    symbol *tmp = symtab_get_temp();
    gencode(current_code, op_type_to_quad_kind(op), tmp, left, right);
    return tmp;
}
