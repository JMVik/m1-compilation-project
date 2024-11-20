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

bool symtab_add_sym(symtab* st, char* sym, sym_type type, error_logger* logger, int lineno);
sym* symtab_get_sym(symtab* st, char* sym);
void add_not_existing_sym_log(char* identifier, error_logger* logger, int lineno);

#endif // SYMTAB_H