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
        mips_add_function(name);
        symtab_add_sym(name, VT_FUNC);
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
            arglist_copy(args, &sym->args.in);
            break;
        case ARGS_OUT:
            arglist_copy(args, &sym->args.out);
            break;
        case ARGS_INOUT:
            arglist_copy(args, &sym->args.inout);
            break;
    }
    args->nb = 0; // Reset the number of args
}

void declare_function_arguments() {
    sym* sym = symtab_get_sym(current_function->name); // TODO: error handling ?
    for (int i = 0; i < sym->args.out.nb; i++) {
        declare_symbol(sym->args.out.sym[i], sym->args.out.types[i], NULL);
    }
}
