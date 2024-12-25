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

typedef struct sym {
    char* sym;
    var_type type;
    args args; // Only used if function
} sym;

typedef struct symtab {
    int nb_sym;
    sym tab[MAX_SYM];
} symtab;

extern symtab* st;

void symtab_init();
void symtab_free();
sym* symtab_add_sym(const char* sym, var_type type);
sym* symtab_get_sym(const char* sym);

void init_arglist(arglist* arglist);
void add_to_arglist(arglist* arglist, const expr* id);
void arglist_copy(arglist* src, arglist* dst);

#endif // SYMTAB_H