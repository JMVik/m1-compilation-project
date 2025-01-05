#ifndef SYMTAB_H
#define SYMTAB_H

#include "types.h"

typedef struct symbol symbol;

typedef enum quad_kind
{
    QK_PLUS,
    QK_MINUS,
    QK_UMINUS,
    QK_MULT,
    QK_DIV,
    QK_MOD,
    QK_COPY,
    QK_CALL,
    QK_CALLPRINT,
    QK_CALLPRINTSTR,
} quad_kind;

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

typedef struct sym_func
{
    code *code;
} sym_func;

typedef union sym_info
{
    sym_var var;   // Only used for variables
    sym_func func; // Only used for functions
} sym_info;

typedef struct symbol
{
    char *name;
    var_type type;
    sym_info info;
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
symbol *symtab_get_func_symbols(int *size);

void symtab_print(void);

code *code_new(void);
void code_free(code *c);
void gencode(code *c, quad_kind kind, symbol *s1, symbol *s2, symbol *s3);
void code_print(const code *c);

#endif // SYMTAB_H