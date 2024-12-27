#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io.h"
#include "../error_logger.h"
#include "../mips.h"
#include "functions.h"

int str_counter = 1;

void printstr(char* str) {
    char strval[32];
    snprintf(strval, sizeof(strval), "str%d", str_counter++);
    mips_add_data(strval, ".asciiz", str);
    mips_print_str(strval);
}

void printid(char* id) {
    sym* entry = symtab_get_sym(id);
    if (!entry) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    } 
    if (entry->type == VT_FUNC) {
        handle_func_call(id);
        print_res_func(id);
    }
    else {
        mips_print_var(entry);
    }
}

void print_res_func(char *func_name) {
    sym* sym_func = symtab_get_sym(func_name); // TODO : error handling ?
    if (sym_func->sym_info.args.out.nb == 0) {
        error_logger_add(ERR_FUNC_NO_OUT_VAR, func_name);
        return;
    }
    sym* out_sym = symtab_get_sym(sym_func->sym_info.args.out.sym[0]);
    mips_print_var(out_sym);
}
