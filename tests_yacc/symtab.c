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
void symtab_init(){
    st = malloc(sizeof(symtab));
    if (!st){
        fprintf(stderr, "Failed to allocate memory for symtab.\n");
        exit(EXIT_FAILURE);
    }
    st->nb_sym = 0;
}

void symtab_free(){
    if (!st) return;
    for (int i=0; i < st->nb_sym; i++){
        free(st->tab[i].sym);
    }
    free(st);
}

//
// Fonction d'ajout/obtention d'un symbole
//
bool symtab_add_sym(char* sym, sym_type type) {
    if (symtab_get_sym(sym) != NULL) {
        char error_message[256];
        snprintf(error_message, sizeof(error_message), "Symbol '%s' already exists.", sym);
        error_logger_add(error_message);
        return false;
    }
    st->tab[st->nb_sym].sym = strdup(sym);
    st->tab[st->nb_sym].type = type;
    st->nb_sym++;
    return true;
}

sym* symtab_get_sym(char* sym) {
    for (int i = 0; i < st->nb_sym; i++) {
        if (strcmp(st->tab[i].sym, sym) == 0) {
            return &st->tab[i];
        }
    }
    return NULL;
}

//
// Fonction d'erreur sur les symboles
//
void add_not_existing_sym_log(char* identifier){
    char error_message[256];
    snprintf(error_message, sizeof(error_message), "Symbol '%s' doesn't exist.", identifier);
    error_logger_add(error_message);
}