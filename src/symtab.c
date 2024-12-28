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
#if DEBUG
    fprintf(stderr, "    Adding symbol to symtab '%s' of type '%s'\n", sym, var_type_to_string(type));
#endif
    st->tab[st->nb_sym].sym = strdup(sym);
    st->tab[st->nb_sym].sym_info.sym_var.has_already_been_declared = false;
    st->tab[st->nb_sym++].type = type;
    switch (type) {
        case VT_INT:
            st->tab[st->nb_sym - 1].sym_info.sym_var.value.ival = 0;
            break;
        case VT_FLOAT:
            st->tab[st->nb_sym - 1].sym_info.sym_var.value.fval = 0.0;
            break;
    }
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

/**
 * Add an expression to an argument list.
 * 
 * WARNING: this method frees expr.
 * @param arglist the argument list.
 * @param expr the expression to add.
 */
void add_to_arglist(arglist *arglist, expr *expr) {
    arglist->sym[arglist->nb] = strdup(expr->expr_info.value.sval);
    arglist->types[arglist->nb++] = expr->type;
    free(expr);
}

void arglist_copy(arglist *src, arglist *dst) {
    dst->nb = src->nb;
    for (int i = 0; i < src->nb; i++) {
        dst->sym[i] = strdup(src->sym[i]);
        dst->types[i] = src->types[i];
    }
}
