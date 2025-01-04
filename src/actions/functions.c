#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../lexer.h"
#include "functions.h"
#include "../mips.h"
#include "../symtab.h"
#include "../types.h"
#include "../error_logger.h"
#include "declarations.h"
#include "operations.h"

#define LABEL_LOOP_FORMAT "loop_%s%d"
#define END_LABEL_LOOP_FORMAT "end_%s%d"

pending_calls* pc = NULL;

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
        error_logger_add(ERR_NO_NAME_PROVIDED);
        return;
    }

    declare_symbol(name, VT_FUNC, false);
    if (strcmp(name, "Main") != 0) {
        mips_add_function(name);
    }
    mips_set_current_function(name);
}

/**
 * End the declaration of a function i.e. reset the current function, add the "end" labels for 
 * the iterations and add the return instruction if the function is not the main function.
 * For the iterations it will generate the following steps :
 *     1) Load the value of the symbol into a register regA
 *     2) Add the value of 1 to the register regA
 *     3) Save the value of regA to the symbol
 *     4) Add a jump to the label of the loop
 *     5) Add the end label of the loop
 */
void end_function_declaration(void) {
#if DEBUG
    fprintf(stderr, "End function declaration\n");
#endif
    const sym* sym_func = symtab_get_sym(current_function->name);
    char label[64] = {0};
    for (int i = sym_func->sym_info.sym_func.iterlist.nb - 1; i >= 0; i--) {
        const iter iteration = sym_func->sym_info.sym_func.iterlist.iterations[i];
        // 1)
        mips_load_from_var_i("$a0", iteration.sym);
        // 2)
        mips_add_1_to_reg("$a0");
        // 3)
        mips_save_reg_to_var_i("$a0", iteration.sym);
        // 4)
        snprintf(label, sizeof(label), LABEL_LOOP_FORMAT, current_function->name, i);
        mips_jump_to_label(label);
        // 5)
        snprintf(label, sizeof(label), END_LABEL_LOOP_FORMAT, current_function->name, i);
        mips_declare_label(label);
    }

    if (current_function && strcmp(current_function->name, "Main") != 0) {
        if (current_function->has_calls) {
            mips_restore_ra();
        }
        mips_add_return();
    }
    current_function = NULL;
}

/**
 * Initialize the pending calls structure.
 */
void pending_calls_init(void) {
    pc = malloc(sizeof(pending_calls));
    if (pc == NULL) {
        fprintf(stderr, "Failed to allocate memory for pending calls.\n");
        exit(EXIT_FAILURE);
    }
    pc->nb = 0;
}

/**
 * Free the pending calls structure.
 */
void pending_calls_free(void) {
    if (pc == NULL) return;
    for (int i = 0; i < pc->nb; i++) {
        free(pc->calls[i].name);
    }
    free(pc);
}

/**
 * Add a pending call to the pending calls structure.
 * 
 * @param func_name The name of the function to call
 * @param line_number The line number of the call
 */
static void add_pending_call(const char* func_name, int line_number) {
    if (pc->nb < MAX_PENDING_CALLS) {
        pc->calls[pc->nb].name = strdup(func_name);
        pc->calls[pc->nb].line = line_number;
        pc->nb++;
    }
}

/**
 * Check the pending calls to see if the functions called are declared.
 */
void check_pending_calls(void) {
    for (int i = 0; i < pc->nb; i++) {
        const sym* sym = symtab_get_sym(pc->calls[i].name);
        if (sym == NULL) {
            error_logger_add_with_line(ERR_FUNC_NEVER_DECLARED, pc->calls[i].line, pc->calls[i].name);
        } else if (sym->type != VT_FUNC) {
            error_logger_add_with_line(ERR_SYM_NOT_A_FUNCTION, pc->calls[i].line, pc->calls[i].name);
        }
    }
}

/**
 * Handle a function call by checking if the function exists and is callable.
 * 
 * @param id The name of the function to call
 */
void handle_func_call(const char* id) {
#if DEBUG
    fprintf(stderr, "  Handle calling function %s\n", id);
#endif
    if (current_function && strcmp(current_function->name, "Main") != 0) {
        current_function->has_calls = true;
    }

    const sym* sym = symtab_get_sym(id);
    mips_call_function(id);

    if (sym == NULL) {
        add_pending_call(id, yylineno);
        return;
    }

    if (!verify_sym_of_type_function(sym)) return;
}

/**
 * Define the arguments of a function i.e. copy the arglist into the
 * current function.
 * 
 * WARNING: this function reset the number of arguments in the arglist.
 * @param args The arguments to define
 * @param type The type of arguments to define
 */
void function_define_arguments(arglist* args, const args_type type) {
#if DEBUG
    fprintf(stderr, "  Defining %d '%s' arguments\n", args->nb, args_type_to_string(type));
#endif
    sym* sym = symtab_get_sym(current_function->name);
    if (verify_sym_not_null(sym, current_function->name)) return;
    if (!verify_sym_of_type_function(sym)) return;
    switch (type) {
        case ARGS_IN:
            arglist_copy(args, &sym->sym_info.sym_func.args.in);
            break;
        case ARGS_OUT:
            arglist_copy(args, &sym->sym_info.sym_func.args.out);
            break;
        case ARGS_INOUT:
            arglist_copy(args, &sym->sym_info.sym_func.args.inout);
            break;
        default:
            char buffer[32] = {0};
            snprintf(buffer, sizeof(buffer), "%d", type);
            error_logger_add(ERR_UNKNOWN_ARG_TYPE, buffer);
            break;
    }
    args->nb = 0; // Reset the number of args
}

/**
 * Declare the arguments of a function i.e. declare the symbols corresponding to the arguments.
 */
void declare_function_arguments(void) {
    const sym* sym = symtab_get_sym(current_function->name);
    if (verify_sym_not_null(sym, current_function->name)) return;
    if (!verify_sym_of_type_function(sym)) return;
    for (int i = 0; i < sym->sym_info.sym_func.args.out.nb; i++) {
        if (sym->sym_info.sym_func.args.out.types[i] == VT_ARRAY) {
            dimlist local_dims = sym->sym_info.sym_func.args.out.dims[i];
            declare_array(sym->sym_info.sym_func.args.out.sym[i], &local_dims, false);
        } else {
            declare_symbol(sym->sym_info.sym_func.args.out.sym[i], sym->sym_info.sym_func.args.out.types[i], false);
        }
    }
    for (int i = 0; i < sym->sym_info.sym_func.args.in.nb; i++) {
        if (sym->sym_info.sym_func.args.in.types[i] == VT_ARRAY) {
            dimlist local_dims = sym->sym_info.sym_func.args.in.dims[i];
            declare_array(sym->sym_info.sym_func.args.in.sym[i], &local_dims, false);
        } else {
            declare_symbol(sym->sym_info.sym_func.args.in.sym[i], sym->sym_info.sym_func.args.in.types[i], false);
        }
    }
    for (int i = 0; i < sym->sym_info.sym_func.args.inout.nb; i++){
        if (sym->sym_info.sym_func.args.inout.types[i] == VT_ARRAY) {
            dimlist local_dims = sym->sym_info.sym_func.args.inout.dims[i];
            declare_array(sym->sym_info.sym_func.args.inout.sym[i], &local_dims, false);
        } else {
            declare_symbol(sym->sym_info.sym_func.args.inout.sym[i], sym->sym_info.sym_func.args.inout.types[i], false);
        }
    }
}

/***
 * End the declaration of the program i.e. add all the variables in the symbol table
 * to the data segment with their value.
 */
void end_program_declaration(void) {
    char buffer[32] = {0};
    for (int i = 0; i < st->nb_sym; i++) {
        if (st->tab[i].type == VT_FLOAT) {
            snprintf(buffer, sizeof(buffer), "%f", st->tab[i].sym_info.sym_var.value.fval);
            mips_add_data(st->tab[i].sym, var_type_to_mips_type(st->tab[i].type), buffer);
        }
        else if (st->tab[i].type == VT_INT) {
            snprintf(buffer, sizeof(buffer), "%d", st->tab[i].sym_info.sym_var.value.ival);
            mips_add_data(st->tab[i].sym, var_type_to_mips_type(st->tab[i].type), buffer);
        }
        else if (st->tab[i].type == VT_ARRAY) {
            if (st->tab[i].sym_info.sym_array.known_size) {
                int size = 1;
                for (int j = 0; j < st->tab[i].sym_info.sym_array.nb_dim; j++) {
                    size *= st->tab[i].sym_info.sym_array.size_dim[j]->expr_info.value.ival;
                }
                size *= 4; // Because we need the size in bytes
                snprintf(buffer, sizeof(buffer), "%d", size);
                mips_add_data_special(st->tab[i].sym, ".space", buffer, ".align 2");
            } else {
                mips_add_data_special(st->tab[i].sym, ".word", "0", ".align 2");
            }
        }
    }
}

/**
 * Get a new iter object which represent an iteration.
 *
 * @param id the symbol associated with the iteration.
 * @param start the expression that starts the iteration.
 * @param stop the expression that stops the iteration.
 * @return the new iteration object or NULL if it fails to allocate memory.
 */
iter* get_new_iter(const char* id, expr* start, expr* stop) {
    iter* it = malloc(sizeof(iter));
    if (it == NULL) {
        error_logger_add(ERR_MALLOC_FAILED);
        return NULL;
    }
    it->sym = strdup(id);
    it->start = start;
    it->stop = stop;
    return it;
}

/**
 * Define the iteration list for the current function.
 *
 * WARNING: this function reset the number of iteration in the iterlsit.
 * @param iterlist 
 */
void function_define_iterlist(iterlist* iterlist) {
    sym* sym_func = symtab_get_sym(current_function->name);
    if (verify_sym_not_null(sym_func, current_function->name)) return;
    sym_func->sym_info.sym_func.iterlist.nb = iterlist->nb;
    for (int i = 0; i < iterlist->nb; i++) {
        sym_func->sym_info.sym_func.iterlist.iterations[i].sym = iterlist->iterations[i].sym;
        sym_func->sym_info.sym_func.iterlist.iterations[i].start = iterlist->iterations[i].start;
        sym_func->sym_info.sym_func.iterlist.iterations[i].stop = iterlist->iterations[i].stop;
    }
    iterlist->nb = 0;
}

/**
 * Declare the function iterations i.e. declare all the symbols used by the iteration
 * and generate the mips to evaluate the start expression of all the iterations before
 * generating the "Rec" segment. Foreach iteration, it will generate the following steps :
 *     1) Declare the symbol of the iteration
 *     2) Evaluate the start expression and save it to the symbol
 *     3) Generate the label of the loop
 *     4) Load the value of the symbol into a register regA
 *     5) Evaluate the stop expression in the register regB
 *     6) Compare the value of regA and regB
 */
void declare_function_iterations(void) {
    const sym* sym_func = symtab_get_sym(current_function->name);
    char label[64] = {0};
    for (int i = 0; i < sym_func->sym_info.sym_func.iterlist.nb; i++) {
        const iter iteration = sym_func->sym_info.sym_func.iterlist.iterations[i];
        // 1)
        declare_symbol(iteration.sym, VT_INT, false);
        // 2)
        handle_assignment_into_reg_i("$a0", iteration.start);
        mips_save_reg_to_var_i("$a0", iteration.sym); 
        // 3)
        snprintf(label, sizeof(label), LABEL_LOOP_FORMAT, current_function->name, i);
        mips_declare_label(label);
        // 4)
        mips_load_from_var_i("$a0", iteration.sym);
        // 5)
        handle_assignment_into_reg_i("$a1", iteration.stop);
        // 6)
        snprintf(label, sizeof(label), END_LABEL_LOOP_FORMAT, current_function->name, i);
        mips_gt_to_label("$a0", "$a1", label);

        free_expr(iteration.start);
        free_expr(iteration.stop);
    }
}