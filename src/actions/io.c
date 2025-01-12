#include "io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "expressions.h"
#include "functions.h"
#include "../symtab.h"
#include "../error_logger.h"
#include "operations.h"

static symbol *global_element_counter = NULL;

void printstr(const char *str)
{
    symbol* sym = expr_str_new(str);
    gencode(current_code, QK_CALLPRINTSTR, sym, NULL, NULL);
}

static void init_global_counter() {
    if (global_element_counter == NULL) {
        global_element_counter = symtab_add_symbol("_global_element_counter", VT_INT);
    }
}

// TODO: vérifier le nombre d'élément affichable par ligne et retourner à la ligne
static void print_full_array_recursive(symbol *array, symbol **iterators, int current_dim) {
    if (current_dim >= array->info.array.size) {
        symbol *offset = expr_op_new(iterators[array->info.array.size - 1], OP_MINUS, expr_int_new(1));
        for (int i = array->info.array.size - 2; i >= 0; i--) {
            symbol *dim_offset = expr_op_new(iterators[i], OP_MINUS, expr_int_new(1));
            for (int j = i + 1; j < array->info.array.size; j++) {
                dim_offset = expr_op_new(dim_offset, OP_MULT, array->info.array.dimensions[j]);
            }
            offset = expr_op_new(offset, OP_PLUS, dim_offset);
        }
        offset = expr_op_new(offset, OP_MULT, expr_int_new(4));

        symbol *tmp_addr = expr_temp_new(VT_TEMP_INT);
        gencode(current_code, QK_COMPUTE_ADDR_OFFSET, tmp_addr, array, offset);
        
        symbol *value = expr_temp_new(VT_TEMP_FLOAT);
        value->is_print_with_newline = true;
        gencode(current_code, QK_ADDR_GET_VALUE, value, tmp_addr, NULL);
        gencode(current_code, QK_CALLPRINT, value, NULL, NULL);

        gencode(current_code, QK_PLUS, global_element_counter, global_element_counter, expr_int_new(1));

        char newline_label[32];
        snprintf(newline_label, sizeof(newline_label), "_newline_check_%s_%d", array->name, global_element_counter->info.var.value.ival++);
        symbol *nl_label = symtab_add_symbol(newline_label, VT_LABEL);
        nl_label->info.label = strdup(newline_label);
        
        symbol *tmp = expr_temp_new(VT_TEMP_INT);
        gencode(current_code, QK_MOD, tmp, global_element_counter, expr_int_new(20));
        gencode(current_code, QK_CMP_NE, tmp, expr_int_new(0), nl_label);

        symbol *newline = expr_str_new("\n");
        newline->is_print_with_newline = false;
        gencode(current_code, QK_CALLPRINTSTR, newline, NULL, NULL);

        gencode(current_code, QK_LABEL, nl_label, NULL, NULL);
        symbol *space = expr_str_new(" ");
        space->is_print_with_newline = true;
        gencode(current_code, QK_CALLPRINTSTR, space, NULL, NULL);

        return;
    }

    char label_name[32];
    snprintf(label_name, sizeof(label_name), "_loop_%d_%s", current_dim, array->name);
    symbol *loop_label = symtab_add_symbol(label_name, VT_LABEL);
    loop_label->info.label = strdup(label_name);

    gencode(current_code, QK_LABEL, loop_label, NULL, NULL);

    print_full_array_recursive(array, iterators, current_dim + 1);

    gencode(current_code, QK_PLUS, iterators[current_dim], iterators[current_dim], expr_int_new(1));

    gencode(current_code, QK_CMP_LE, iterators[current_dim], array->info.array.dimensions[current_dim], loop_label);

    gencode(current_code, QK_COPY, iterators[current_dim], expr_int_new(1), NULL);
}

static void print_full_array(symbol *array) {
    init_global_counter();
    gencode(current_code, QK_COPY, global_element_counter, expr_int_new(0), NULL);

    symbol **iterators = malloc(array->info.array.size * sizeof(symbol*));
    for (int i = 0; i < array->info.array.size; i++) {
        char iter_name[32];
        snprintf(iter_name, sizeof(iter_name), "_i%d_%s_", i, array->name);
        iterators[i] = symtab_add_symbol(iter_name, VT_INT);
        gencode(current_code, QK_COPY, iterators[i], expr_int_new(1), NULL);
    }

    print_full_array_recursive(array, iterators, 0);
    
    free(iterators);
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
    if (sym->type == VT_ARRAY) {
        print_full_array(sym);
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
        check_alloc_array(sym);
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

    const symbol* first_out = func_get_first_out_or_inout(func);
    if (first_out != NULL)
    {
        printid(first_out->name);
    }
}

void print_array_value(symbol *array)
{
    if (array == NULL)
    {
        error_logger_add(ERR_ARRAY_REF_NOT_EXIST);
        return;
    }

    // On récupère tmp_adress = tab + index
    symbol *tmp_address = expr_temp_new(VT_TEMP_INT);
    gencode(current_code, QK_COMPUTE_ADDR_OFFSET, tmp_address, array->info.array_ref.array, array->info.array_ref.index);

    // On récupère tmp_value = tab[index]
    symbol *tmp_value = expr_temp_new(VT_TEMP_FLOAT);
    gencode(current_code, QK_ADDR_GET_VALUE, tmp_value, tmp_address, NULL);

    // On peut afficher la valeur de tab[index]
    gencode(current_code, QK_CALLPRINT, tmp_value, NULL, NULL);
}
