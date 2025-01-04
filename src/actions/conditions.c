#include "conditions.h"

#include <stdio.h>
#include <string.h>

#include "operations.h"
#include "../symtab.h"
#include "../mips.h"
#include "../error_logger.h"

#define COND_FORMAT "%s_cond%d"
#define END_COND_FORMAT "%s_end_cond%d"

int stack[64];
int nb = 0;

/**
 * Handles a condition i.e. generate the mips code for the condition left_expr cmp right_expr
 *
 * Warning: this method fress left_expr and right_expr
 * @param left_expr The left expression
 * @param cmp The comparison type
 * @param right_expr The right expression
 */
void handle_start_condition(expr* left_expr, const cmp_type cmp, expr* right_expr) {
    sym* symbol_func = symtab_get_sym(current_function->name);

    // Stack the number of the condition
    symbol_func->sym_info.sym_func.condition_stack[symbol_func->sym_info.sym_func.condition_index++] = symbol_func->sym_info.sym_func.condition_counter;
    symbol_func->sym_info.sym_func.condition_counter++;

    char buffer_label[128] = {0};
    const int condition_number = symbol_func->sym_info.sym_func.condition_stack[symbol_func->sym_info.sym_func.condition_index - 1];
    snprintf(buffer_label, sizeof(buffer_label), COND_FORMAT, symbol_func->sym, condition_number);

    if (left_expr->type == VT_INT && right_expr->type == VT_INT) {
        handle_assignment_into_reg_i("$a0", left_expr);
        handle_assignment_into_reg_i("$a1", right_expr);
        mips_add_comparison_i("$a0", "$a1", inverse_cmp_type(cmp), buffer_label);
    } else if ((left_expr->type == VT_FLOAT && right_expr->type == VT_FLOAT) ||
               (left_expr->type == VT_INT && right_expr->type == VT_FLOAT) ||
               (left_expr->type == VT_FLOAT && right_expr->type == VT_INT)) {
        handle_assignment_into_reg_f("$f0", left_expr);
        handle_assignment_into_reg_f("$f1", right_expr);
        mips_add_comparison_f("$f0", "$f1", inverse_cmp_type(cmp), buffer_label);
    } else {
        error_logger_add(ERR_COND_TYPE_COMPATIBILITY, var_type_to_string(left_expr->type), var_type_to_string(right_expr->type));
    }

    free_expr(left_expr);
    free_expr(right_expr);
}

/**
 * Handles the end of a condition i.e. generate the mips code for the end of a condition where the condition
 * is true. It will generate the jump to the end of the condition block and declare the label for the "else" block.
 */
void handle_finish_condition_true(void) {
    //MAYBE-TODO: que passo if the blockinst is empty ?
    const sym* symbol_func = symtab_get_sym(current_function->name);

    const int condition_number = symbol_func->sym_info.sym_func.condition_stack[symbol_func->sym_info.sym_func.condition_index - 1];
    char buffer_label[128] = {0};
    snprintf(buffer_label, sizeof(buffer_label), END_COND_FORMAT, symbol_func->sym, condition_number);
    mips_jump_to_label(buffer_label);
    snprintf(buffer_label, sizeof(buffer_label), COND_FORMAT, symbol_func->sym, condition_number);
    mips_declare_label(buffer_label);
}

/**
 * Handles the end of a condition i.e. generate the mips code for the end of a condition where the condition
 * is false. It will generate the label for the end of the condition block.
 */
void handle_finish_condition_false(void) {
    //MAYBE-TODO: que passo if the blockinst is empty ?
    sym* symbol_func = symtab_get_sym(current_function->name);

    // Unstack the number of the condition
    const int condition_number = symbol_func->sym_info.sym_func.condition_stack[--symbol_func->sym_info.sym_func.condition_index];
    char buffer_label[128] = {0};
    snprintf(buffer_label, sizeof(buffer_label), END_COND_FORMAT, symbol_func->sym, condition_number);
    mips_jump_to_label(buffer_label);
    mips_declare_label(buffer_label);
}