#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "functions.h"
#include "../mips.h"
#include "../symtab.h"
#include "../types.h"
#include "../error_logger.h"
#include "declarations.h"

void begin_function_declaration(const char* name) {
#if DEBUG
    fprintf(stderr, "Begin function declaration : %s\n", name);
#endif
    if (!name) {
        fprintf(stderr, "No function name provided\n"); // TODO: Error handling
        return;
    }

    if (strcmp(name, "Main") != 0) {
        declare_symbol(name, VT_FUNC, false);
        mips_add_function(name);
    }
    mips_set_current_function(name);
}

void end_function_declaration() {
#if DEBUG
    fprintf(stderr, "End function declaration\n");
#endif
    if (current_function && strcmp(current_function->name, "Main") != 0) {
        add_instruction("jr $ra");
    }
    current_function = NULL;
}

expr get_symbol_func(const char *id) {
    sym* sym = symtab_get_sym(id);
    if (!sym) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return (expr){ .type = VT_FUNC, .value.sval = (char*)id };
    } else {
        return (expr){ .type = VT_FUNC, .value.sval = sym->sym };
    }
}

void handle_func_call(const char* id) {
    sym* sym = symtab_get_sym(id);
    if (!sym) {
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

void function_define_arguments(arglist* args, args_type type) {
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

void declare_function_arguments() {
    sym* sym = symtab_get_sym(current_function->name); // TODO: error handling ?
    for (int i = 0; i < sym->sym_info.args.out.nb; i++) {
        declare_symbol(sym->sym_info.args.out.sym[i], sym->sym_info.args.out.types[i], NULL);
    }
}

void end_program_declaration() {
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
