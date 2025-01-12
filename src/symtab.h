#ifndef SYMTAB_H
#define SYMTAB_H

#include "types.h"

#include <stdbool.h>

typedef struct symbol symbol;

typedef struct quad
{
    quad_kind kind;
    symbol *s1;
    symbol *s2;
    symbol *s3;
#if DEBUG
    char* debug_msg;
    bool is_special;
#endif
} quad;

typedef struct code
{
    int capacity;
    int nextquad;
    quad *quads;
} code;

typedef struct sym_var
{
    union
    {
        int ival;
        float fval;
        char *sval;
    } value;
    bool declared_with_const_value;
} sym_var;

typedef struct iter
{
    symbol *sym_iter;          // Le symbole de l'itérateur
    symbol *sym_label;         // Le label pour revenir au début de la boucle
    quad *quad_goto;           // Le quad de la comparaison de la condition de la boucle
    int index_quad_start_expr; // Index du quad de l'expression de départ
} iter;

typedef struct iterlist
{
    iter *iters;
    int capacity;
    int size;
} iterlist;

typedef struct stack_cond
{
    symbol **labels;   // Les labels des conditions
    int *quad_indexes; // Les indexes des quads de la condition
    int capacity;
    int size;
} stack_cond;

typedef struct stack_int
{
    int *values;
    int capacity;
    int size;
} stack_int;

typedef struct arglist
{
    symbol **args;
    int capacity;
    int size;
} arglist;

typedef struct loclist
{
    symbol **locales;
    int capacity;
    int size;
} loclist;

typedef struct sym_func
{
    code *code;
    iterlist iterlist;
    int cond_counter;

    stack_cond stack_cond_true;
    stack_cond stack_cond_false;
    stack_int stack_cond_counter;
    stack_int stack_end_cond;

    args_type selected_args_type;
    arglist args_in;
    arglist args_out;
    arglist args_inout;
    loclist loclist;
} sym_func;

typedef struct array_symbols
{
    symbol **symbols;
    int capacity;
    int size;
} array_symbols;

typedef struct sym_array
{
    symbol **dimensions; // Les symboles contenant le résultat des expressions des dimensions
    int size;            // La taille du tableau i.e. le nombre de dimensions
    int capacity;
    bool known_size;        // Si la taille du tableau est connue à savoir que des dimensions de type constantes par défaut à true
    code **code_dimensions; // Le code qui permet de générer les dimensions
    bool *dim_computable;   // Si la dimension est calculable
    array_symbols symbols;  // Une table associative pour les symboles utilisés pour les dimensions du tableau
    bool allocated;
} sym_array;

typedef struct sym_array_ref
{
    symbol *array;
    symbol *index;
} sym_array_ref;

typedef union sym_info
{
    sym_var var;     // Seulement pour les variables
    sym_func func;   // Seulement pour les fonctions
    char *label;     // Seulement pour les labels
    sym_array array; // Seulement pour les tableaux
    sym_array_ref array_ref; // Seulement pour les références de tableau
} sym_info;

typedef struct symbol
{
    char *name;
    var_type type;
    sym_info info;
    bool has_already_been_declared;
    bool is_print_with_newline;
} symbol;

typedef struct symtab
{
    int capacity;
    int size;
    symbol *symbols;
} symtab;

extern symtab *st;
extern symbol *current_function;
extern code *current_code;

void symtab_init(void);
void symtab_free(void);
symbol *symtab_add_symbol(const char *name, var_type type);
symbol *symtab_get_symbol(const char *name);
symbol *symtab_get_symbol_str_by_value(const char *value);
symbol *symtab_get_symbol_const_int_by_value(int value);
symbol *symtab_get_symbol_const_float_by_value(float value);
symbol *symtab_get_func_symbols(int *size);
symbol *symtab_get_temp(var_type type);
void symtab_delete_symbol_by_name(const char *name);
void symtab_func_add_iter(symbol *func, symbol *sym_iter, symbol *sym_label, quad *q);
void symtab_func_add_to_stack_true(symbol *func, int quad);
void symtab_func_add_to_stack_false(symbol *func, int quad);
void symtab_func_add_cond_counter(symbol *func, int cond_counter);
void symtab_func_add_end_cond(symbol *func, int end_cond);
void symtab_func_add_arg(symbol *func, args_type type, symbol *arg);
void symtab_func_add_local(symbol *func, symbol *local);
int symtab_func_get_bytes_for_stack(const symbol *func);
void symtab_array_add_dimension(symbol *array, symbol *dim);
int symtab_array_get_size(const symbol *array);
bool symtab_array_all_dims_computable(const symbol *array);
bool symtab_array_has_complex_dim(const symbol *array);
void symtab_array_add_symbols_with_value(symbol *array, symbol *sym);
bool symtab_array_symbols_with_value_present(const symbol *array, const symbol *sym);
bool symtab_exists_only_in_in_args(const symbol* sym);

void symtab_print(void);
void symtab_func_print_args(const symbol *func);
void symtab_func_print_locales(const symbol *func);
void symtab_print_symbol_value(const symbol* sym);

code *code_new(void);
void code_free(code *c);
void gencode(code *c, quad_kind kind, symbol *s1, symbol *s2, symbol *s3);
void gencode_debug(code *c, quad_kind kind, const char *debug_msg);
quad *code_get_quad_arg1(const code *c, const symbol *s);
int code_get_quad_arg1_index(const code *c, const symbol *s);
void code_insert_at(const code *c, int index_element, int new_place);
void code_copy(code *c_dst, const code *c_src);

void code_print(const code *c);
void quad_print(const quad* q, int index);

#endif // SYMTAB_H