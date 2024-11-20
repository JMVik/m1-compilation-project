#include "symtab.h"
#include "error_logger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

bool symtab_add_sym(symtab* st, char* sym, sym_type type, error_logger* logger, int lineno) {
    if (symtab_get_sym(st, sym) != NULL) {
        char error_message[256];
        snprintf(error_message, sizeof(error_message), "Symbol '%s' already exists.", sym);
        error_logger_add(logger, error_message, lineno);
        return false;
    }
    st->tab[st->nb_sym].sym = strdup(sym);
    st->tab[st->nb_sym].type = type;
    st->nb_sym++;
    return true;
}

sym* symtab_get_sym(symtab* st, char* sym) {
    for (int i = 0; i < st->nb_sym; i++) {
        if (strcmp(st->tab[i].sym, sym) == 0) {
            return &st->tab[i];
        }
    }
    return NULL;
}

void add_not_existing_sym_log(char* identifier, error_logger* logger, int lineno){
    char error_message[256];
    snprintf(error_message, sizeof(error_message), "Symbol '%s' doesn't exist.", identifier);
    error_logger_add(logger, error_message, lineno);
}