#ifndef SYMTAB_H
#define SYMTAB_H

#define MAX_SYM 256

typedef struct sym {
    char* sym;
} sym;

typedef struct symtab {
    int nb_sym;
    sym tab[MAX_SYM];
} symtab;

void add_sym(symtab* st, char* sym);
sym* get_sym(symtab* st, char* sym);

#endif // SYMTAB_H