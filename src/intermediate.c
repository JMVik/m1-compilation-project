#include "intermediate.h"

#include <stdio.h>
#include <stdlib.h>

#include "mips.h"
#include "symtab.h"
#include "temp.h"

code* code_generating = NULL;

static void add_data(void);
static void generate_functions(void);
static void generate_code(void);
static void generate_copy(const quad* q);
static void generate_operation(const quad* q);

void generate_mips(const char *filename)
{
    temp_reg_create();
    mips_create_output();

    add_data();
    generate_functions();

    mips_write_to_file(filename);
    mips_free();
    temp_reg_free();
}

static void add_data(void)
{
    for (int i = 0; i < st->size; i++)
    {
        const symbol *sym = &st->symbols[i];
        switch (sym->type)
        {
        case VT_STRING:
            mips_add_data(sym->name, ".asciiz", sym->info.var.value.sval);
            break;
        case VT_INT:
            mips_add_data(sym->name, ".word", "0");
            break;
        case VT_FLOAT:
            mips_add_data(sym->name, ".float", "0.0");
            break;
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
        code_generating = funcs[i].info.func.code;
        generate_code();
    }
    free(funcs);
}

static void generate_code(void)
{
    for (int i = 0; i < code_generating->nextquad; i++)
    {
        const quad *q = &code_generating->quads[i];
        switch (q->kind)
        {
        case QK_CALLPRINTSTR:
            mips_print_str(q->s1->name);
            break;
        case QK_COPY:
            generate_copy(q);
            break;
        case QK_CALLPRINT:
            mips_print_id(q->s1);
            break;
        case QK_MINUS:
        case QK_PLUS:
        case QK_MOD:
        case QK_DIV:
        case QK_MULT:
            generate_operation(q);
            break;
        }
    }
}

static void generate_copy(const quad *q)
{
    switch (q->s1->type)
    {
    case VT_INT: // s1 is an integer variable
        if (q->s2->type == VT_CONSTANT_INT)   // s2 is a constant integer variable
        {
            mips_assign_reg_i("$t0", q->s2->info.var.value.ival);
            mips_save_reg_to_var_i("$t0", q->s1->name);
        }
        else if (q->s2->type == VT_INT)       // s2 is an integer variable
        {
            mips_load_from_var_i("$t0", q->s2->name);
            mips_save_reg_to_var_i("$t0", q->s1->name);
        }
        else if (q->s2->type == VT_TEMP_INT)  // s2 is a temporary integer variable
        {
            mips_move_i("$t0", temp_reg_get(q->s2->name));
            mips_save_reg_to_var_i("$t0", q->s1->name);
        }
        break;
    case VT_FLOAT: // s1 is a float variable
        if (q->s2->type == VT_CONSTANT_FLOAT) // s2 is a constant float variable
        {
            mips_assign_reg_f("$f0", q->s2->info.var.value.fval);
            mips_save_reg_to_var_f("$f0", q->s1->name);
        }
        else if (q->s2->type == VT_FLOAT)     // s2 is a float variable
        {
            mips_load_from_var_f("$f0", q->s2->name);
            mips_save_reg_to_var_f("$f0", q->s1->name);
        }
        break;
    }
}

/**
 * (OP, s1, s2, s3)
 *
 * @param q 
 */
static void generate_operation(const quad* q)
{
    static int next_tmp_reg = 0;
    char buffer_reg[16] = {0};
    snprintf(buffer_reg, sizeof(buffer_reg), "$t%d", next_tmp_reg);

    if (q->s1->type == VT_TEMP_INT)
    {
        if (q->s2->type == VT_INT)
        {
            mips_load_from_var_i("$t8", q->s2->name);
        }
        else if (q->s2->type == VT_CONSTANT_INT)
        {
            mips_assign_reg_i("$t8", q->s2->info.var.value.ival);
        }
        else if (q->s2->type == VT_TEMP_INT)
        {
            mips_move_i("$t8", temp_reg_get(q->s2->name));
        }

        if (q->s3->type == VT_CONSTANT_INT)
        {
            mips_assign_reg_i("$t9", q->s3->info.var.value.ival);
        }
        else if (q->s3->type == VT_INT)
        {
            mips_load_from_var_i("$t9", q->s3->name);
        }
        else if (q->s3->type == VT_TEMP_INT)
        {
            mips_move_i("$t9", temp_reg_get(q->s3->name));
        }
        mips_add_operation_i(buffer_reg, "$t8", "$t9", quad_kind_to_op_type(q->kind));
        temp_reg_add(buffer_reg, q->s1->name);
    }

    next_tmp_reg = (next_tmp_reg + 1) % 8;
}
