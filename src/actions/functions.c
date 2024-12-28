#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "functions.h"
#include "../mips.h"
#include "../symtab.h"
#include "../types.h"
#include "../error_logger.h"
#include "declarations.h"

/**
 * Begin the declaration of a function i.e. add the function to the symbol table and 
 * set the current function to the one being declared.
 * 
 * @param name The name of the function
 */
void begin_function_declaration(const char* name) {
#if DEBUG
    fprintf(stderr, "Begin function declaration : %s\n", name);
#endif
    if (name == NULL) {
        fprintf(stderr, "No function name provided\n"); // TODO: Error handling
        return;
    }

    if (strcmp(name, "Main") != 0) {
        declare_symbol(name, VT_FUNC, false);
        mips_add_function(name);
    }
    mips_set_current_function(name);
}

/**
 * End the declaration of a function i.e. reset the current function.
 */
void end_function_declaration(void) {
#if DEBUG
    fprintf(stderr, "End function declaration\n");
#endif
    if (current_function && strcmp(current_function->name, "Main") != 0) {
        mips_add_return();
    }
    current_function = NULL;
}

/**
 * Handle a function call by checking if the function exists and is callable.
 * 
 * @param id The name of the function to call
 */
void handle_func_call(const char* id) {
    const sym* sym = symtab_get_sym(id);
    if (sym == NULL) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }
    if (sym->type != VT_FUNC) {
        error_logger_add(ERR_SYM_IS_NOT_A_FUNCTION, id);
        return;
    }
#if DEBUG
    fprintf(stderr, "  Handle calling function %s\n", id);
#endif
    mips_call_function(id);
}

/**
 * Define the arguments of a function.
 * 
 * WARNING: this function reset the number of arguments in the arglist.
 * @param args The arguments to define
 * @param type The type of arguments to define
 */
void function_define_arguments(arglist* args, const args_type type) {
#if DEBUG
    fprintf(stderr, "  Defining %d '%s' arguments\n", args->nb, args_type_to_string(type));
#endif
    sym* sym = symtab_get_sym(current_function->name); // TODO: error handling ?
    switch (type) {
        case ARGS_IN:
            arglist_copy(args, &sym->sym_info.args.in);
            break;
        case ARGS_OUT:
            arglist_copy(args, &sym->sym_info.args.out);
            break;
        case ARGS_INOUT:
            arglist_copy(args, &sym->sym_info.args.inout);
            break;
    }
    args->nb = 0; // Reset the number of args
}

/**
 * Declare the arguments of a function i.e. declare the symbols corresponding to the arguments.
 */
void declare_function_arguments(void) {
    const sym* sym = symtab_get_sym(current_function->name); // TODO: error handling ?
    for (int i = 0; i < sym->sym_info.args.out.nb; i++) {
        declare_symbol(sym->sym_info.args.out.sym[i], sym->sym_info.args.out.types[i], false);
    }
    for (int i = 0; i < sym->sym_info.args.in.nb; i++) {
        declare_symbol(sym->sym_info.args.in.sym[i], sym->sym_info.args.in.types[i], false);
    }
    for (int i = 0; i < sym->sym_info.args.inout.nb; i++){
        declare_symbol(sym->sym_info.args.inout.sym[i], sym->sym_info.args.inout.types[i], false);
    }
}

/***
 * End the declaration of the program i.e. add all the variables in the symbol table
 * to the data segment.
 */
void end_program_declaration(void) {
    char buffer[32] = {0};
    for (int i = 0; i < st->nb_sym; i++) {
        if (st->tab[i].type != VT_FUNC) {
            if (st->tab[i].type == VT_FLOAT) {
                snprintf(buffer, sizeof(buffer), "%f", st->tab[i].sym_info.sym_var.value.fval);
            } else {
                snprintf(buffer, sizeof(buffer), "%d", st->tab[i].sym_info.sym_var.value.ival);
            }
            mips_add_data(st->tab[i].sym, var_type_to_mips_type(st->tab[i].type), buffer);
        }
    }
}
