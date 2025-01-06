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
} sym_var;

typedef struct iter
{
    symbol *sym_iter;
    symbol *sym_start;
    symbol *sym_end;
    symbol *sym_label;
    quad *quad_goto;
    int index_quad_start_expr;
} iter;

typedef struct iterlist
{
    iter *iters;
    int capacity;
    int size;
} iterlist;

typedef struct stack_cond
{
    symbol **labels;
    int *quad_indexes;
    int capacity;
    int size;
} stack_cond;

typedef struct stack_int
{
    int *values;
    int capacity;
    int size;
} stack_int;

typedef struct sym_func
{
    code *code;
    iterlist iterlist;
    int cond_counter;

    stack_cond stack_cond_true;
    stack_cond stack_cond_false;
    stack_int stack_cond_counter;
    stack_int stack_end_cond;
} sym_func;

typedef union sym_info
{
    sym_var var;   // Only used for variables
    sym_func func; // Only used for functions
    char *label;   // Only used for labels
} sym_info;

typedef struct symbol
{
    char *name;
    var_type type;
    sym_info info;
    bool has_already_been_declared;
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
void symtab_add_iter_to_func(symbol *func, symbol *sym_iter, symbol *sym_start, symbol *sym_end, symbol *sym_label, quad *q);
void symtab_func_add_to_stack_true(symbol *func, int quad);
void symtab_func_add_to_stack_false(symbol *func, int quad);
void symtab_func_add_cond_counter(symbol *func, int cond_counter);
void symtab_func_add_end_cond(symbol *func, int end_cond);

void symtab_print(void);

code *code_new(void);
void code_free(code *c);
void gencode(code *c, quad_kind kind, symbol *s1, symbol *s2, symbol *s3);
quad *code_get_quad_arg1(const code *c, const symbol *s);
void code_insert_at(const code *c, int index_element, int new_place);

void code_print(const code *c);

#endif // SYMTAB_H