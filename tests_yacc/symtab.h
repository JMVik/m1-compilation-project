#ifndef SYMTAB_H
#define SYMTAB_H

#include <stdbool.h>
#include "error_logger.h"

#define MAX_SYM 256

typedef enum sym_type {
    SINT,
    SFLOAT
} sym_type;

typedef struct sym {
    char* sym;
    sym_type type;
} sym;

typedef struct symtab {
    int nb_sym;
    sym tab[MAX_SYM];
} symtab;

extern symtab* st;

void symtab_init();
void symtab_free();
bool symtab_add_sym(char* sym, sym_type type);
sym* symtab_get_sym(char* sym);
void add_sym_error_log(char* sentence, char* sym);

#endif // SYMTAB_H