#include "functions.h"

#include "../symtab.h"
#include "declarations.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "expressions.h"

#define LABEL_LOOP_FORMAT "%s_loop%d"
#define END_LABEL_LOOP_FORMAT "%s_endloop%d"
#define LABEL_FORMAT "__lbl%d"

int label_counter = 1;

void declare_function(const char *id)
{
    symtab_add_symbol(id, VT_FUNCTION);
}

void end_declare_function(void)
{
    if (current_function->info.func.iterlist.size == 0)
        return;

    char buffer_name[128] = {0};
    char buffer_label[128] = {0};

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

    char buffer_name[128] = {0};
    char buffer_label[128] = {0};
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
