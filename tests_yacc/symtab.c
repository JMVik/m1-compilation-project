#include "symtab.h"

#include <string.h>

void symtab_add_sym(symtab* st, char* sym, sym_type type) {
    st->tab[st->nb_sym].sym = strdup(sym);
    st->tab[st->nb_sym].type = type;
    st->nb_sym++;
}

sym* symtab_get_sym(symtab* st, char* sym) {
    for (int i = 0; i < st->nb_sym; i++) {
        if (strcmp(st->tab[i].sym, sym) == 0) {
            return &st->tab[i];
        }
    }
    return NULL;
}
