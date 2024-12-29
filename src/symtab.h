#ifndef SYMTAB_H
#define SYMTAB_H

#include <stdbool.h>

#include "types.h"

#define MAX_SYM 256

typedef struct sym_var {
    bool has_already_been_declared;
    union {
        int ival;
        float fval;
    } value;
} sym_var;

typedef struct sym_func {
    args args;
    iterlist iterlist;
} sym_func;

typedef union sym_info {
    sym_var sym_var;   // Only used if sym is a variable
    sym_func sym_func; // Only used if sym is a function
} sym_info;

typedef struct sym {
    char* sym;
    var_type type;
    sym_info sym_info;
} sym;

typedef struct symtab {
    int nb_sym;
    sym tab[MAX_SYM];
} symtab;

extern symtab* st;

void symtab_init(void);
void symtab_free(void);
sym* symtab_add_sym(const char* sym, var_type type);
sym* symtab_get_sym(const char* sym);

#endif // SYMTAB_H