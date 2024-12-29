#include "declarations.h"
#include "../error_logger.h"
#include "../mips.h"
#include "operations.h"

#include <stdio.h>
#include <stdlib.h>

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
        if (symbol->sym_info.sym_var.has_already_been_declared) {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        } else {
            symbol->sym_info.sym_var.has_already_been_declared = from_loc;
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
        if (symbol->sym_info.sym_var.has_already_been_declared) {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        } else {
            symbol->sym_info.sym_var.has_already_been_declared = true;
            symbol->sym_info.sym_var.value.ival = expr_value->expr_info.value.ival;
        }
        break;
    case VT_FLOAT:
        if (symbol->sym_info.sym_var.has_already_been_declared) {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        } else {
            symbol->sym_info.sym_var.has_already_been_declared = true;
            symbol->sym_info.sym_var.value.fval = expr_value->expr_info.value.fval;
        }
        break;
    }
}