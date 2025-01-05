#include "symtab.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

symtab *st = NULL;
symbol *current_function = NULL;
code *current_code = NULL;

#define BUFFER_STR_SIZE 32
#define TEMP_FORMAT "__tmp%d"

#define SYMTAB_INIT_CAPACITY 1024
#define CODE_INIT_CAPACITY 1024
#define SYM_FUNC_ITER_CAPACITY 32

int temp_counter = 1;

void symtab_init(void)
{
    st = malloc(sizeof(symtab));
    if (st == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for symtab.\n");
        exit(EXIT_FAILURE);
    }
    st->size = 0;
    st->capacity = SYMTAB_INIT_CAPACITY;
    st->symbols = malloc(st->capacity * sizeof(symbol));
    if (st->symbols == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for symtab symbols.\n");
        exit(EXIT_FAILURE);
    }
    current_function = symtab_add_symbol("Main", VT_FUNCTION);
    current_code = current_function->info.func.code;
}

void symtab_free(void)
{
    if (st == NULL)
        return;
    for (int i = 0; i < st->size; i++)
    {
        free(st->symbols[i].name);
        switch (st->symbols[i].type)
        {
        case VT_STRING:
            free(st->symbols[i].info.var.value.sval);
            break;
        case VT_FUNCTION:
            code_free(st->symbols[i].info.func.code);
            free(st->symbols[i].info.func.iterlist.iters);
            break;
        case VT_LABEL:
            free(st->symbols[i].info.label);
            break;
        }
    }
    free(st->symbols);
    free(st);
}

symbol *symtab_add_symbol(const char *name, const var_type type)
{
    st->symbols[st->size].name = strdup(name);
    st->symbols[st->size].type = type;
    switch (type)
    {
    case VT_FUNCTION:
        st->symbols[st->size].info.func.code = code_new();
        current_code = st->symbols[st->size].info.func.code;
        st->symbols[st->size].info.func.iterlist.size = 0;
        st->symbols[st->size].info.func.iterlist.capacity = SYM_FUNC_ITER_CAPACITY;
        st->symbols[st->size].info.func.iterlist.iters = malloc(SYM_FUNC_ITER_CAPACITY * sizeof(iter));
        if (st->symbols[st->size].info.func.iterlist.iters == NULL)
        {
            fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function iterations.\n");
            exit(EXIT_FAILURE);
        }
        break;
    case VT_INT:
        st->symbols[st->size].info.var.value.ival = 0;
        break;
    case VT_FLOAT:
        st->symbols[st->size].info.var.value.fval = 0.0f;
        break;
    }
    st->size++;
    return &st->symbols[st->size - 1];
}

symbol *symtab_get_symbol(const char *name)
{
    for (int i = 0; i < st->size; i++)
        if (strcmp(st->symbols[i].name, name) == 0)
            return &st->symbols[i];
    return NULL;
}

symbol *symtab_get_symbol_str_by_value(const char *value)
{
    for (int i = 0; i < st->size; i++)
        if (st->symbols[i].type == VT_STRING && strcmp(st->symbols[i].info.var.value.sval, value) == 0)
            return &st->symbols[i];
    return NULL;
}

symbol *symtab_get_symbol_const_int_by_value(const int value)
{
    for (int i = 0; i < st->size; i++)
        if (st->symbols[i].type == VT_CONSTANT_INT && st->symbols[i].info.var.value.ival == value)
            return &st->symbols[i];
    return NULL;
}

symbol *symtab_get_symbol_const_float_by_value(const float value)
{
    for (int i = 0; i < st->size; i++)
        if (st->symbols[i].type == VT_FLOAT && st->symbols[i].info.var.value.fval == value)
            return &st->symbols[i];
    return NULL;
}

symbol *symtab_get_func_symbols(int *size)
{
    int count = 0;
    for (int i = 0; i < st->size; i++)
        if (st->symbols[i].type == VT_FUNCTION)
            count++;

    symbol *symbols = malloc(count * sizeof(symbol));
    if (symbols == NULL)
    {
        fprintf(stderr, "Failed to allocate memory for function symbols.\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0, j = 0; i < st->size; i++)
        if (st->symbols[i].type == VT_FUNCTION)
            symbols[j++] = st->symbols[i];
    *size = count;

    return symbols;
}

symbol *symtab_get_temp(const var_type type)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), TEMP_FORMAT, temp_counter++);
    return symtab_add_symbol(buffer_name, type);
}

void symtab_add_iter_to_func(symbol *func, symbol *sym_iter, symbol *sym_start, symbol *sym_end, symbol *sym_label, quad *q)
{
    func->info.func.iterlist.iters[func->info.func.iterlist.size].sym_iter = sym_iter;
    func->info.func.iterlist.iters[func->info.func.iterlist.size].sym_start = sym_start;
    func->info.func.iterlist.iters[func->info.func.iterlist.size].sym_end = sym_end;
    func->info.func.iterlist.iters[func->info.func.iterlist.size].sym_label = sym_label;
    func->info.func.iterlist.iters[func->info.func.iterlist.size].quad_goto = q;
    func->info.func.iterlist.size++;
}

void symtab_print(void)
{
    printf("Symbol table:\n");
    printf("  [idx] | %16s | %12s | value\n", "Name", "Type");
    printf("  ------|------------------|--------------|------------------\n");
    for (int i = 0; i < st->size; i++)
    {
        switch (st->symbols[i].type)
        {
        case VT_CONSTANT_INT:
        case VT_INT:
            printf("  [%3d] | %16s | %12s | %d\n", i, st->symbols[i].name, var_type_to_string(st->symbols[i].type), st->symbols[i].info.var.value.ival);
            break;
        case VT_CONSTANT_FLOAT:
        case VT_FLOAT:
            printf("  [%3d] | %16s | %12s | %f\n", i, st->symbols[i].name, var_type_to_string(st->symbols[i].type), st->symbols[i].info.var.value.fval);
            break;
        case VT_STRING:
            printf("  [%3d] | %16s | %12s | %s\n", i, st->symbols[i].name, var_type_to_string(st->symbols[i].type), st->symbols[i].info.var.value.sval);
            break;
        case VT_LABEL:
            printf("  [%3d] | %16s | %12s | %s\n", i, st->symbols[i].name, var_type_to_string(st->symbols[i].type), st->symbols[i].info.label);
            break;
        default:
            printf("  [%3d] | %16s | %12s | x\n", i, st->symbols[i].name, var_type_to_string(st->symbols[i].type));
            break;
        }
    }
}

code *code_new(void)
{
    code *c = malloc(sizeof(code));
    if (c == NULL)
    {
        fprintf(stderr, "Failed to allocate memory for code.\n");
        exit(EXIT_FAILURE);
    }
    c->capacity = CODE_INIT_CAPACITY;
    c->quads = malloc(c->capacity * sizeof(quad));
    if (c->quads == NULL)
    {
        fprintf(stderr, "Failed to allocate memory for code quads.\n");
        exit(EXIT_FAILURE);
    }
    c->nextquad = 0;
    return c;
}

void code_free(code *c)
{
    if (c == NULL)
        return;
    free(c->quads);
    free(c);
}

void gencode(code *c, const quad_kind kind, symbol *s1, symbol *s2, symbol *s3)
{
    c->quads[c->nextquad].kind = kind;
    c->quads[c->nextquad].s1 = s1;
    c->quads[c->nextquad].s2 = s2;
    c->quads[c->nextquad].s3 = s3;
    c->nextquad++;
}

quad *code_get_quad_arg1(const code *c, const symbol *s)
{
    for (int i = 0; i < c->nextquad; i++)
        if (c->quads[i].s1 == s)
            return &c->quads[i];
    return NULL;
}

void code_insert_at(const code *c, const int index_element, const int new_place)
{
    const quad elem_to_move = c->quads[index_element];

    if (index_element < new_place)
        for (int i = index_element; i < new_place; i++)
            c->quads[i] = c->quads[i + 1];
    else
        for (int i = index_element; i > new_place; i--)
            c->quads[i] = c->quads[i - 1];

    c->quads[new_place] = elem_to_move;
}

void code_print(const code *c)
{
    for (int i = 0; i < c->nextquad; i++)
    {
        printf("  [%3d] (%s, %s, %s, %s)\n", i, quad_kind_to_string(c->quads[i].kind),
               c->quads[i].s1 == NULL ? "?" : c->quads[i].s1->name,
               c->quads[i].s2 == NULL ? "?" : c->quads[i].s2->name,
               c->quads[i].s3 == NULL ? "?" : c->quads[i].s3->name);
    }
}
