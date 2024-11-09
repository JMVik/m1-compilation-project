#ifndef SYMTAB_H
#define SYMTAB_H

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

void symtab_add_sym(symtab* st, char* sym, sym_type type);
sym* symtab_get_sym(symtab* st, char* sym);

#endif // SYMTAB_H