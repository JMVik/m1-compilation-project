#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io.h"
#include "../error_logger.h"
#include "../mips.h"

int str_counter = 1;

void io_printstr(char* str) {
    char strval[32];
    sprintf(strval, "str%d", str_counter++);
    mips_add_data(strval, ".asciiz", str);
    mips_print_str(strval);
}

void io_printid(char* id) {
    sym* entry = symtab_get_sym(id);
    if (!entry) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
    } else {
        mips_print_var(entry);
    }
    fprintf(stderr, "Print id: %s\n", id);
}