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
    symbol* sym = symtab_get_symbol_const_int_by_value(ival);
    if (sym == NULL)
        sym = symtab_add_symbol(buffer_name, VT_CONSTANT_INT);
    sym->info.var.value.ival = ival;
    return sym;
}

symbol *expr_float_new(const float fval)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), CONSTANT_FORMAT, constant_counter++);
    symbol* sym = symtab_get_symbol_const_float_by_value(fval);
    if (sym == NULL)
        sym = symtab_add_symbol(buffer_name, VT_CONSTANT_FLOAT);
    sym->info.var.value.fval = fval;
    return sym;
}

symbol *expr_op_new(symbol *left, const op_type op, symbol *right)
{
    var_type res_type = VT_TEMP_INT;
    // TODO: gencode pour la conversion de "right" au bon type
    switch (left->type)
    {
    case VT_CONSTANT_INT:
    case VT_INT:
        res_type = VT_TEMP_INT;
        break;
    case VT_CONSTANT_FLOAT:
    case VT_FLOAT:
        res_type = VT_TEMP_FLOAT;
        break;
    }
    symbol *tmp = symtab_get_temp(res_type);
    gencode(current_code, op_type_to_quad_kind(op), tmp, left, right);
    return tmp;
}
