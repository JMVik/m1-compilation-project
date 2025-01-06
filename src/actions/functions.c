#include "functions.h"

#include "../symtab.h"
#include "declarations.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "expressions.h"

#define LABEL_LOOP_FORMAT "%s_loop%d"
#define END_LABEL_LOOP_FORMAT "%s_endloop%d"
#define LABEL_COND_TRUE_FORMAT "%s_condtrue%d"
#define LABEL_COND_FALSE_FORMAT "%s_condfalse%d"
#define LABEL_END_COND_FORMAT "%s_endcond%d"
#define LABEL_FORMAT "__lbl%d"

#define LABEL_BUFFER 128

int label_counter = 1;

void declare_function(const char *id)
{
    symtab_add_symbol(id, VT_FUNCTION);
}

void end_declare_function(void)
{
    if (current_function->info.func.iterlist.size == 0)
        return;

    char buffer_name[LABEL_BUFFER] = {0};
    char buffer_label[LABEL_BUFFER] = {0};

    const iterlist *current_function_iterlist = &current_function->info.func.iterlist;
    for (int i = current_function_iterlist->size - 1; i >= 0; i--)
    {
        const iter *current_iter = &current_function_iterlist->iters[i];
        gencode(current_code, QK_PLUS, current_iter->sym_iter, current_iter->sym_iter, expr_int_new(1));
        gencode(current_code, QK_GOTO, current_iter->sym_label, NULL, NULL);

        snprintf(buffer_label, sizeof(buffer_label), END_LABEL_LOOP_FORMAT, current_function->name, i);
        snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
        symbol *end_label = symtab_add_symbol(buffer_name, VT_LABEL);
        end_label->info.label = strdup(buffer_label);
        gencode(current_code, QK_LABEL, end_label, NULL, NULL);
        current_iter->quad_goto->s3 = end_label;
    }
}

void declare_expr_start_iteration(void)
{
    current_function->info.func.iterlist.iters[current_function->info.func.iterlist.size].index_quad_start_expr = current_code->nextquad;
}

void declare_iteration(const char *id, symbol *s1, symbol *s2)
{
    const int start_quad = current_function->info.func.iterlist.iters[current_function->info.func.iterlist.size].index_quad_start_expr;
    declare_variable_assign(id, s1);
    symbol *iter_var = symtab_get_symbol(id);
    code_insert_at(current_code, current_code->nextquad - 1, start_quad);

    char buffer_name[LABEL_BUFFER] = {0};
    char buffer_label[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    snprintf(buffer_label, sizeof(buffer_label), LABEL_LOOP_FORMAT, current_function->name, current_function->info.func.iterlist.size);
    symbol *iter_label = symtab_add_symbol(buffer_name, VT_LABEL);
    iter_label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, iter_label, NULL, NULL);
    const int last_quad = current_code->nextquad - 1;
    code_insert_at(current_code, last_quad, start_quad + 1);

    symtab_add_iter_to_func(current_function, iter_var, s1, s2, iter_label, &current_code->quads[current_code->nextquad]);
    gencode(current_code, QK_CMP_GT, iter_var, s2, NULL); // if iter_var > s2 goto NULL
}

void declare_condition(symbol *left, const cmp_type cmp, symbol *right)
{
    symtab_func_add_to_stack_true(current_function, current_code->nextquad);
    gencode(current_code, cmp_type_to_quad_kind(cmp), left, right, NULL); // if left cmp right goto NULL
    symtab_func_add_to_stack_false(current_function, current_code->nextquad);
    gencode(current_code, QK_GOTO, NULL, NULL, NULL); // goto NULL
}

void start_cond_true(void)
{
    char buffer_name[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    char buffer_label[LABEL_BUFFER] = {0};
    snprintf(buffer_label, sizeof(buffer_label), LABEL_COND_TRUE_FORMAT, current_function->name, current_function->info.func.cond_counter++);
    symbol *label = symtab_add_symbol(buffer_name, VT_LABEL);
    label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, label, NULL, NULL);
    current_function->info.func.stack_cond_true.labels[current_function->info.func.stack_cond_true.size - 1] = label;
    symtab_func_add_cond_counter(current_function, current_function->info.func.cond_counter - 1);
}

void finish_cond_true(bool bloc_instr_empty)
{
    const int quad_index = current_function->info.func.stack_cond_true.quad_indexes[--current_function->info.func.stack_cond_true.size];
    current_code->quads[quad_index].s3 = current_function->info.func.stack_cond_true.labels[current_function->info.func.stack_cond_true.size];
    symtab_func_add_end_cond(current_function, current_code->nextquad);
    gencode(current_code, QK_GOTO, NULL, NULL, NULL); // goto ? to the end of the condition
}

void start_cond_false(void)
{
    char buffer_name[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    char buffer_label[LABEL_BUFFER] = {0};
    const int condcounter = current_function->info.func.stack_cond_counter.values[current_function->info.func.stack_cond_counter.size - 1];
    snprintf(buffer_label, sizeof(buffer_label), LABEL_COND_FALSE_FORMAT, current_function->name, condcounter);
    symbol *label = symtab_add_symbol(buffer_name, VT_LABEL);
    label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, label, NULL, NULL);
    current_function->info.func.stack_cond_false.labels[current_function->info.func.stack_cond_false.size - 1] = label;
}

void finish_cond_false(bool bloc_instr_empty)
{
    int quad_index = current_function->info.func.stack_cond_false.quad_indexes[--current_function->info.func.stack_cond_false.size];
    current_code->quads[quad_index].s1 = current_function->info.func.stack_cond_false.labels[current_function->info.func.stack_cond_false.size];

    char buffer_name[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    char buffer_label[LABEL_BUFFER] = {0};
    const int condcounter = current_function->info.func.stack_cond_counter.values[--current_function->info.func.stack_cond_counter.size];
    snprintf(buffer_label, sizeof(buffer_label), LABEL_END_COND_FORMAT, current_function->name, condcounter);
    symbol *end_label = symtab_add_symbol(buffer_name, VT_LABEL);
    end_label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, end_label, NULL, NULL);

    quad_index = current_function->info.func.stack_end_cond.values[--current_function->info.func.stack_end_cond.size];
    current_code->quads[quad_index].s1 = end_label;
}