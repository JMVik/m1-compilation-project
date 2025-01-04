#ifndef SYMTAB_H
#define SYMTAB_H

#include <stdbool.h>

#include "types.h"

#define MAX_SYM 256
#define MAX_COND 64

typedef struct sym_var {
    union {
        int ival;
        float fval;
    } value;
    bool declared_with_value;
} sym_var;

typedef struct sym_func {
    args args;
    iterlist iterlist;
    int condition_counter;
    int condition_stack[MAX_COND];
    int condition_index;
} sym_func;

typedef struct sym_array {
    bool known_size;
    expr* size_dim[MAX_DIM];
    int nb_dim;
} sym_array;

typedef union sym_info {
    sym_var sym_var;     // Only used if sym is a variable
    sym_func sym_func;   // Only used if sym is a function
    sym_array sym_array; // Only used if sym is an array
} sym_info;

typedef struct sym {
    char* sym;
    var_type type;
    sym_info sym_info;
    bool has_already_been_declared;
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
bool verify_sym_not_null(const sym* sym, const char* sym_name);
bool verify_sym_of_type_function(const sym* sym);

#endif // SYMTAB_H