#ifndef SYMTAB_H
#define SYMTAB_H

#include <stdbool.h>

#include "types.h"

#define MAX_SYM 256
#define MAX_NB_ARGS 32

typedef struct arglist {
    char* sym[MAX_NB_ARGS];
    var_type types[MAX_NB_ARGS];
    int nb;
} arglist;

typedef struct args {
    arglist in;
    arglist out;
    arglist inout;
} args;

typedef struct sym_var {
    bool has_already_been_declared;
    union {
        int ival;
        float fval;
    } value;
} sym_var;

typedef union sym_info {
    sym_var sym_var; // Only used if sym is a variable
    args args;       // Only used if sym is a function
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

void add_to_arglist(arglist *arglist, expr *expr);
void arglist_copy(const arglist* src, arglist* dst);

#endif // SYMTAB_H