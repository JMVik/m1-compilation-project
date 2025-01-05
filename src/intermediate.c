#include "intermediate.h"

#include <stdlib.h>

#include "mips.h"
#include "symtab.h"

static void add_data(void);
static void generate_functions(void);
static void generate_code(const code *code);

void generate_mips(const char *filename)
{
    mips_create_output();

    add_data();
    generate_functions();

    mips_write_to_file(filename);
    mips_free();
}

static void add_data(void)
{
    for (int i = 0; i < st->size; i++)
    {
        const symbol *sym = &st->symbols[i];
        if (sym->type == VT_STRING)
        {
            mips_add_data(sym->name, ".asciiz", sym->info.var.value.sval);
        }
    }
}

static void generate_functions(void)
{
    int size = 0;
    symbol *funcs = symtab_get_func_symbols(&size);
    for (int i = 0; i < size; i++)
    {
        mips_add_function(funcs[i].name);
        mips_set_current_function(funcs[i].name);
        generate_code(funcs[i].info.func.code);
    }
    free(funcs);
}

static void generate_code(const code *code)
{
    for (int i = 0; i < code->nextquad; i++)
    {
        const quad *q = &code->quads[i];
        switch (q->kind)
        {
        case QK_CALLPRINTSTR:
            mips_print_str(q->s1->name);
            break;
        }
    }
}