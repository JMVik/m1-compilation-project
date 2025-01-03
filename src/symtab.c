#include "symtab.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

symtab* st = NULL;

/**
 * Initialize the symbol table, if it fails, exit the program.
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
 * Free all the symbols and the symbol table itself.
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
    st->tab[st->nb_sym].has_already_been_declared = false;
    st->tab[st->nb_sym++].type = type;
    switch (type) {
    case VT_INT:
        st->tab[st->nb_sym - 1].sym_info.sym_var.value.ival = 0;
        st->tab[st->nb_sym - 1].sym_info.sym_var.declared_with_value = false;
        break;
    case VT_FLOAT:
        st->tab[st->nb_sym - 1].sym_info.sym_var.value.fval = 0.0f;
        st->tab[st->nb_sym - 1].sym_info.sym_var.declared_with_value = false;
        break;
    }
    return &st->tab[st->nb_sym - 1];
}

/**
 * Get a symbol from the symbol table, if it doesn't exist return NULL.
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
 * Check if a symbol is used in the size of an array dimension, only if the size of the array is not known.
 *
 * @param symbol the symbol to check.
 * @return true if the symbol is used in the size of an array dimension, false otherwise.
 */
//bool sym_used_in_array_size_dim(const sym* symbol) {
//    for (int i = 0; i < st->nb_sym; i++) {
//        if (st->tab[i].type == VT_ARRAY && !st->tab[i].sym_info.sym_array.known_size) {
//            for (int j = 0; j < st->tab[i].sym_info.sym_array.nb_dim; j++) {
//                if (expr_has_sym(st->tab[i].sym_info.sym_array.size_dim[j], symbol)) {
//                    return true;
//                }
//            }
//        }
//    }
//    return false;
//}
