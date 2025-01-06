#include "expressions.h"

#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>

#include "../error_logger.h"

#define BUFFER_STR_SIZE 32
#define CONSTANT_FORMAT "__cst%d"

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
    symbol *sym = symtab_get_symbol_const_int_by_value(ival);
    if (sym == NULL)
        sym = symtab_add_symbol(buffer_name, VT_CONSTANT_INT);
    sym->info.var.value.ival = ival;
    return sym;
}

symbol *expr_float_new(const float fval)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), CONSTANT_FORMAT, constant_counter++);
    symbol *sym = symtab_get_symbol_const_float_by_value(fval);
    if (sym == NULL)
        sym = symtab_add_symbol(buffer_name, VT_CONSTANT_FLOAT);
    sym->info.var.value.fval = fval;
    return sym;
}

symbol *expr_op_new(symbol *left, const op_type op, symbol *right)
{
    const bool left_int = left != NULL && (left->type == VT_INT || left->type == VT_CONSTANT_INT || left->type == VT_TEMP_INT);
    const bool right_int = right != NULL && (right->type == VT_INT || right->type == VT_CONSTANT_INT || right->type == VT_TEMP_INT);

    if (op == OP_UMINUS)
    {
        symbol *tmp = symtab_get_temp(left_int ? VT_TEMP_INT : VT_TEMP_FLOAT);

        // Ici on ajoute artificiellement un -1 pour pouvoir multiplier par -1
        symbol *minus_one;
        if (tmp->type == VT_TEMP_INT)
            minus_one = expr_int_new(-1);
        else
            minus_one = expr_float_new(-1);

        gencode(current_code, op_type_to_quad_kind(OP_MULT), tmp, left, minus_one);
        return tmp;
    }

    var_type res_type;
    if (left_int != right_int)
        res_type = VT_TEMP_FLOAT;
    else
        res_type = left_int ? VT_TEMP_INT : VT_TEMP_FLOAT;

    switch (op)
    {
    case OP_MOD:
    case OP_DIV:
        if ((right->type == VT_CONSTANT_INT && right->info.var.value.ival == 0) ||
            (right->type == VT_CONSTANT_FLOAT && right->info.var.value.fval == 0.0f))
        {
            error_logger_add(ERR_DIV_BY_ZERO);
            return NULL;
        }
        break;
    }

    symbol *tmp = symtab_get_temp(res_type);
    gencode(current_code, op_type_to_quad_kind(op), tmp, left, right);
    return tmp;
}
