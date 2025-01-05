#include "io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../symtab.h"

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
        fprintf(stderr, "Error: undeclared identifier %s\n", id);
        exit(1);
    }
    gencode(current_code, QK_CALLPRINT, sym, NULL, NULL);
}