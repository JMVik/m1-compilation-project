#include "symtab.h"

#include <string.h>

void add_sym(symtab* st, char* sym) {
    st->tab[st->nb_sym].sym = strdup(sym);
    st->nb_sym++;
}

sym* get_sym(symtab* st, char* sym) {
    for (int i = 0; i < st->nb_sym; i++) {
        if (strcmp(st->tab[i].sym, sym) == 0) {
            return &st->tab[i];
        }
    }
    return NULL;
}
