#include "symtab.h"
#include "error_logger.h"
#include "lexer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

symtab* st = NULL;

//
// Fonctions d'initialisation et de destruction
//
void symtab_init() {
    st = malloc(sizeof(symtab));
    if (!st){
        fprintf(stderr, "Failed to allocate memory for symtab.\n");
        exit(EXIT_FAILURE);
    }
    st->nb_sym = 0;
}

void symtab_free() {
    if (!st) return;
    for (int i = 0; i < st->nb_sym; i++) {
        free(st->tab[i].sym);
    }
    free(st);
}

//
// Fonction d'ajout/obtention d'un symbole
//
sym* symtab_add_sym(const char* sym, var_type type) {
    if (symtab_get_sym(sym) != NULL) {
        error_logger_add(ERR_SYM_ALREADY_EXIST, sym);
        return NULL;
    }
    st->tab[st->nb_sym].sym = strdup(sym);
    st->tab[st->nb_sym++].type = type;
    return &st->tab[st->nb_sym - 1];
}

sym* symtab_get_sym(const char* sym) {
    for (int i = 0; i < st->nb_sym; i++) {
        if (strcmp(st->tab[i].sym, sym) == 0) {
            return &st->tab[i];
        }
    }
    return NULL;
}

void init_arglist(arglist *arglist) {
    arglist->nb = 0;
}

void add_to_arglist(arglist *arglist, const expr *id) {
    arglist->sym[arglist->nb] = strdup(id->value.sval);
    arglist->types[arglist->nb++] = id->type;
}

void arglist_copy(arglist *src, arglist *dst) {
    dst->nb = src->nb;
    for (int i = 0; i < src->nb; i++) {
        dst->sym[i] = strdup(src->sym[i]);
        dst->types[i] = src->types[i];
    }
}
