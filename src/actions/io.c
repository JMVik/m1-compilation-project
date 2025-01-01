#include <stdio.h>
#include <stdlib.h>
#include "io.h"
#include "../error_logger.h"
#include "../mips.h"
#include "functions.h"
#include "operations.h"

int str_counter = 1;

/**
 * Genererate a MIPS instruction to print a string and add the string to the data segment.
 * 
 * @param str The string to print.
 */
void printstr(const char* str) {
    char strval[32];
    snprintf(strval, sizeof(strval), "str%d", str_counter++);
    mips_add_data(strval, ".asciiz", str);
    mips_print_str(strval);
}

/**
 * Generate a MIPS instruction to print the value of a variable.
 * 
 * @param id The variable to print.
 */
void printid(char* id) {
    const sym* entry = symtab_get_sym(id);
    if (entry == NULL) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    } 
    if (entry->type == VT_FUNC) {
        error_logger_add(ERR_SYM_IS_NOT_A_VAR, id);
        return;
    }
    mips_print_var(entry);
}

/**
 * Generate a MIPS instruction to print the result of a function.
 * 
 * @param func_name The function to print.
 */
void print_res_func(char *func_name) {
    const sym* sym_func = symtab_get_sym(func_name); // TODO : error handling ?
    if (sym_func->sym_info.sym_func.args.out.nb == 0) {
        error_logger_add(ERR_FUNC_NO_OUT_VAR, func_name);
        return;
    }
    const sym* out_sym = symtab_get_sym(sym_func->sym_info.sym_func.args.out.sym[0]);
    mips_print_var(out_sym);
}

void handle_read(char *id) {
    const sym* entry = symtab_get_sym(id);
    if (entry == NULL) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }
    if (entry->type == VT_FUNC) {
        error_logger_add(ERR_SYM_IS_NOT_A_VAR, id);
        return;
    }
    mips_read_var(entry);
}

/**
 * Generate a MIPS instruction to print the value of an array.
 *
 * WARNING: this method will reset the number of expressions in the exprlist and frees all the expression inside.
 * @param id The array to print.
 * @param exprlist The list of expressions to access the array.
 */
void print_array_value(char* id, exprlist* exprlist) {
    const sym* entry = symtab_get_sym(id);
    if (entry == NULL) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }
    if (entry->type != VT_ARRAY) {
        error_logger_add(ERR_SYM_IS_NOT_AN_ARRAY, id);
        return;
    }
    if (entry->sym_info.sym_array.nb_dim != exprlist->nb) {
        error_logger_add(ERR_ARRAY_DIM_MISMATCH, id, entry->sym_info.sym_array.nb_dim, exprlist->nb);
        return;
    }
    compute_addr_offset_into_reg("$t8", entry, exprlist);
    mips_load_addr_in_reg_f("$t8", "$f0");
    mips_print_value_from_reg_f("$f0");
    exprlist->nb = 0;
}