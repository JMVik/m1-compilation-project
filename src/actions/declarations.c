#include "declarations.h"
#include "../error_logger.h"
#include "../mips.h"
#include "operations.h"

#include <stdio.h>
#include <stdlib.h>

static bool check_if_array_has_know_size(const dimlist* dimlist);

/**
 * Declare a symbole named "id" of type "sym_type" i.e. add it to the symbol table.
 * If it is a variable declaration, the "from_loc" parameter indicates if the declaration comes from the "loc" segment.
 * 
 * @param id the name of the symbol.
 * @param sym_type the type of the symbol.
 * @param from_loc indicates if the declaration come from "loc" segment. 
 */
void declare_symbol(const char* id, const var_type sym_type, const bool from_loc) {
#if DEBUG
    fprintf(stderr, "  Declaring symbol '%s' of type '%s\n", id, var_type_to_string(sym_type));
#endif
    sym* symbol = symtab_get_sym(id);
    if (symbol == NULL) {
        symbol = symtab_add_sym(id, sym_type);
    }
    switch (symbol->type) {
    case VT_INT:
    case VT_FLOAT:
        if (symbol->has_already_been_declared) {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        } else {
            symbol->has_already_been_declared = from_loc;
        }
        break;
    }
}

/**
 * Declare a symbol with a value which is computed with an expression. This method
 * will add the symbol to the symbol table and sets its value.
 * 
 * WARNING: this methode frees expr.
 * @param id the name of the symbol.
 * @param expr_value the expression to compute the value of the symbol.
 */
void declare_symbol_with_value(const char *id, expr *expr_value) {
#if DEBUG
    fprintf(stderr, "  Declaring symbol '%s' with value\n", id);
#endif
    force_compute_operation(expr_value);
    sym* symbol = symtab_get_sym(id);
    if (symbol == NULL) {
        symbol = symtab_add_sym(id, expr_value->type);
    }
    switch (symbol->type) {
    case VT_INT:
        if (symbol->has_already_been_declared) {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        } else {
            symbol->has_already_been_declared = true;
            symbol->sym_info.sym_var.value.ival = expr_value->expr_info.value.ival;
            symbol->sym_info.sym_var.declared_with_value = true;
        }
        break;
    case VT_FLOAT:
        if (symbol->has_already_been_declared) {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        } else {
            symbol->has_already_been_declared = true;
            symbol->sym_info.sym_var.value.fval = expr_value->expr_info.value.fval;
            symbol->sym_info.sym_var.declared_with_value = true;
        }
        break;
    }
}

/**
 * Declare an array with a name "id" and a list of dimensions "dimlist".
 * If the array is declared in the "loc" segment, the "from_loc" parameter must be set to true.
 *
 * WARNING: this method reset the number of dimensions in the dimlist.
 * @param id the name of the array.
 * @param dimlist the list of dimensions of the array.
 * @param from_loc indicates if the declaration come from "loc" segment.
 */
void declare_array(const char* id, dimlist* dimlist, const bool from_loc) {
    sym* symbol = symtab_get_sym(id);
    if (symbol == NULL) {
        symbol = symtab_add_sym(id, VT_ARRAY);
    }

    if (symbol->has_already_been_declared) {
        error_logger_add(ERR_SYM_ALREADY_EXIST, id);
    } else {
        symbol->has_already_been_declared = from_loc;
        symbol->sym_info.sym_array.nb_dim = dimlist->nb;
        for (int i = 0; i < dimlist->nb; i++) {
            if (dimlist->dim[i]->type != VT_INT) {
                error_logger_add(ERR_ARRAY_DIM_TYPE_NOT_ALLOWED, id, var_type_to_string(dimlist->dim[i]->type));
                return;
            }
            symbol->sym_info.sym_array.size_dim[i] = dimlist->dim[i];
        }
        symbol->sym_info.sym_array.known_size = check_if_array_has_know_size(dimlist);
    }
#if DEBUG
    fprintf(stderr, "  Declaring array '%s' with %d dim (size know at compile time : %s)\n", id, dimlist->nb, symbol->sym_info.sym_array.known_size ? "Yes" : "No");
#endif
    dimlist->nb = 0;
}

/**
 * Check if all the dimensions of an array are known at compile time.
 * A dimension is known at compile time if the expression is computable or if the expression consist
 * of only variables which are declared with a value.
 *
 * @param dimlist the list of dimensions of the array.
 * @return true if all the dimensions are known at compile time, false otherwise.
 */
static bool check_if_array_has_know_size(const dimlist* dimlist) {
    bool result = true;
    for (int i = 0; i < dimlist->nb; i++) { // ERREUR ICI -> dimlist->dim[i] est NULL
        expr* expr_value = dimlist->dim[i];
        if (expr_has_only_var_which_are_declared_with_value(expr_value)) {
            force_compute_operation(expr_value);
        } else {
            result = false;
        }
    }
    return result;
}