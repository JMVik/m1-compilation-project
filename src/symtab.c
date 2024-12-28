#include "symtab.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

symtab* st = NULL;

/**
 * Initialize the symbol table.
 */
void symtab_init(void) {
    st = malloc(sizeof(symtab));
    if (st == NULL) {
        fprintf(stderr, "Failed to allocate memory for symtab.\n");
        exit(EXIT_FAILURE);
    }
    st->nb_sym = 0;
}

/**
 * Free the symbol table.
 */
void symtab_free(void) {
    if (st == NULL) return;
    for (int i = 0; i < st->nb_sym; i++) {
        free(st->tab[i].sym);
    }
    free(st);
}

/**
 * Add a symbol to the symbol table.
 * In case of a variable, the value is initialized to 0.
 * 
 * @param sym the symbol to add.
 * @param type the type of the symbol.
 * @return the symbol added.
 */
sym* symtab_add_sym(const char* sym, const var_type type) {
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
        st->tab[st->nb_sym - 1].sym_info.sym_var.value.fval = 0.0f;
        break;
    }
    return &st->tab[st->nb_sym - 1];
}

/**
 * Get a symbol from the symbol table, if it doesnt exist return NULL.
 * 
 * @param sym the symbol to get.
 * @return the symbol if it exists, NULL otherwise.
 */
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
 * WARNING: this method frees expr and allocates memory for the string in the argument list.
 * @param arglist the argument list.
 * @param expr the expression to add.
 */
void add_to_arglist(arglist *arglist, expr *expr) {
    arglist->sym[arglist->nb] = strdup(expr->expr_info.value.sval);
    arglist->types[arglist->nb++] = expr->type;
    free(expr);
}

/**
 * Copy an argument list.
 * 
 * WARNING: this method allocates memory for the strings in the destination argument list.
 * @param src the source argument list.
 * @param dst the destination argument list.
 */
void arglist_copy(const arglist *src, arglist *dst) {
    dst->nb = src->nb;
    for (int i = 0; i < src->nb; i++) {
        dst->sym[i] = strdup(src->sym[i]);
        dst->types[i] = src->types[i];
    }
}