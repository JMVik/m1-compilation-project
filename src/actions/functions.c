#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "functions.h"
#include "../mips.h"
#include "../symtab.h"
#include "../types.h"
#include "../error_logger.h"

void functions_begin_function_declaration(const char* name) {
    if (!name) {
        fprintf(stderr, "No function name provided\n"); // TODO: Error handling
        return;
    }

    fprintf(stderr, "Begin function declaration: %s\n", name);
    if (strcmp(name, "Main") != 0) {
        mips_add_function(name);
        symtab_add_sym(name, GFUNC);
    }
    mips_set_current_function(name);
}

void functions_end_function_declaration() {
    if (current_function && strcmp(current_function->name, "Main") != 0) {
        //add_instruction("jr $ra");
    }
    current_function = NULL;
    fprintf(stderr, "End function declaration\n");
}