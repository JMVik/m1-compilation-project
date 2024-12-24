#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "functions.h"
#include "../mips.h"
#include "../symtab.h"
#include "../types.h"
#include "../error_logger.h"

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
        symtab_add_sym(name, GFUNC);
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
        return (expr){ .type = GFUNC, .value.sval = (char*)id };
    } else {
        return (expr){ .type = GFUNC, .value.sval = sym->sym };
    }
}

void handle_func_call(const expr *expr) {
    mips_call_function(expr->value.sval);
}
