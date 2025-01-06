#include "io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../symtab.h"
#include "../error_logger.h"

#define BUFFER_STR_SIZE 32
#define STR_FORMAT "__str%d"

int str_counter = 1;

void printstr(const char *str)
{
    symbol *sym = symtab_get_symbol_str_by_value(str);
    if (sym == NULL)
    {
        char buffer_name[BUFFER_STR_SIZE] = {0};
        snprintf(buffer_name, sizeof(buffer_name), STR_FORMAT, str_counter++);
        sym = symtab_add_symbol(buffer_name, VT_STRING);
        sym->info.var.value.sval = strdup(str);
    }
    gencode(current_code, QK_CALLPRINTSTR, sym, NULL, NULL);
}

void printid(const char *id)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }
    if (sym->type == VT_INT || sym->type == VT_FLOAT)
    {
        gencode(current_code, QK_CALLPRINT, sym, NULL, NULL);
        return;
    }
    error_logger_add(ERR_SYM_IS_NOT_A_VAR, id);
}

void readid(const char *id)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }
    if (sym->type == VT_INT || sym->type == VT_FLOAT)
    {
        gencode(current_code, QK_CALLREAD, sym, NULL, NULL);
        return;
    }
    error_logger_add(ERR_SYM_IS_NOT_A_VAR, id);
}

void printrescall(const char *id)
{
    const symbol *func = symtab_get_symbol(id);
    if (func == NULL)
    {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }

    if (func->type != VT_FUNCTION)
    {
        error_logger_add(ERR_SYM_IS_NOT_A_FUNCTION, id);
        return;
    }

    //TODO: on devrait faire un warning mais quand même print le premier "out" de la fonction
    if (func->info.func.args_out.size >= 1)
    {
        printid(func->info.func.args_out.args[0]->name);
        return;
    }

    //TODO: pareil un warning mais on print le premier "inout" de la fonction
    if (func->info.func.args_inout.size >= 1)
    {
        printid(func->info.func.args_inout.args[0]->name);
        return;
    }

    error_logger_add(ERR_FUNC_HAS_NO_RETURN, id);
}
