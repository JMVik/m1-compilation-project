#include "symtab.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

symtab *st = NULL;
symbol *current_function = NULL;
code *current_code = NULL;

#define BUFFER_STR_SIZE 32
#define TEMP_FORMAT "_tmp%d_"

#define SYMTAB_INIT_CAPACITY 1024
#define CODE_INIT_CAPACITY 1024
#define SYM_FUNC_ITER_CAPACITY 32
#define SYM_FUNC_STACK_COND_CAPACITY 32
#define SYM_FUNC_ARGS_CAPACITY 32
#define SYM_FUNC_LOCALS_CAPACITY 32
#define SYM_ARRAY_DIM_CAPACITY 16
#define SYM_ARRAY_SYMBOLS_CAPACITY 64

int temp_counter = 1;

static void symtab_init_func(symbol *func);
static void symtab_init_array(symbol *array);
static void symtab_free_symbol(const symbol *sym);
static void symtab_free_func(const symbol *func);
static void symtab_free_array(const symbol *array);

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
}

void symtab_free(void)
{
    if (st == NULL)
        return;
    for (int i = 0; i < st->size; i++)
        symtab_free_symbol(&st->symbols[i]);
    free(st->symbols);
    free(st);
}

symbol *symtab_add_symbol(const char *name, const var_type type)
{
    st->symbols[st->size].name = strdup(name);
    st->symbols[st->size].type = type;
    st->symbols[st->size].has_already_been_declared = false;
    switch (type)
    {
    case VT_FUNCTION:
        symtab_init_func(&st->symbols[st->size]);
        break;
    case VT_INT:
        st->symbols[st->size].info.var.value.ival = 0;
        st->symbols[st->size].info.var.declared_with_const_value = false;
        break;
    case VT_FLOAT:
        st->symbols[st->size].info.var.value.fval = 0.0f;
        break;
    case VT_ARRAY:
        symtab_init_array(&st->symbols[st->size]);
        break;
    case VT_ARRAY_REF:
        st->symbols[st->size].info.array_ref.array = NULL;
        st->symbols[st->size].info.array_ref.index = NULL;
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
        if (st->symbols[i].type == VT_CONSTANT_FLOAT && st->symbols[i].info.var.value.fval == value)
            return &st->symbols[i];
    return NULL;
}

/**
 * Cette méthode permet d'obtenir une liste de tous les symboles de type "VT_FUNCTION".
 * Elle retournera un tableau alloué dynamiquement, il est de la responsabilité de l'appelant
 * de le free. Elle remplira aussi la taille de ce tableau via la varaible "size"
 *
 * @param size [IN/OUT] la taille du tableau retourné
 * @return un tableau de symboles de type "VT_FUNCTION" alloué dynamiquement
 */
symbol *symtab_get_func_symbols(int *size)
{
    int count = 0;
    for (int i = 0; i < st->size; i++)
        if (st->symbols[i].type == VT_FUNCTION)
            count++;

    symbol *symbols = malloc(count * sizeof(symbol));
    if (symbols == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function symbols.\n");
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

/**
 * Cette méthode permet de détruire un symbole à savoir libérer la mémoire allouée associé au symbole
 * mais aussi l'enlever de la table des symboles et de déplacer plus haut les suivants.
 *
 * @param name le nom du symbole à détruire.
 */
void symtab_delete_symbol_by_name(const char *name)
{
    if (name == NULL)
        return;

    for (int i = 0; i < st->size; i++)
    {
        if (strcmp(st->symbols[i].name, name) == 0)
        {
            symtab_free_symbol(&st->symbols[i]);
            memmove(&st->symbols[i], &st->symbols[i + 1], (st->size - i - 1) * sizeof(symbol));
            memset(&st->symbols[st->size - 1], 0, sizeof(symbol));
            st->size--;
            return;
        }
    }
}

static void symtab_iterlist_realloc(iterlist *list) {
    list->capacity *= 2;
    iter *new_iters = realloc(list->iters, list->capacity * sizeof(iter));
    if (new_iters == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to reallocate memory for iterlist.\n");
        exit(EXIT_FAILURE);
    }
    list->iters = new_iters;
}

static void symtab_stack_cond_realloc(stack_cond *stack) {
    stack->capacity *= 2;
    symbol **new_labels = realloc(stack->labels, stack->capacity * sizeof(symbol *));
    int *new_quad_indexes = realloc(stack->quad_indexes, stack->capacity * sizeof(int));
    if (new_labels == NULL || new_quad_indexes == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to reallocate memory for stack_cond.\n");
        exit(EXIT_FAILURE);
    }
    stack->labels = new_labels;
    stack->quad_indexes = new_quad_indexes;
}

static void symtab_stack_int_realloc(stack_int *stack) {
    stack->capacity *= 2;
    int *new_values = realloc(stack->values, stack->capacity * sizeof(int));
    if (new_values == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to reallocate memory for stack_int.\n");
        exit(EXIT_FAILURE);
    }
    stack->values = new_values;
}

static void symtab_arglist_realloc(arglist *list) {
    list->capacity *= 2;
    symbol **new_args = realloc(list->args, list->capacity * sizeof(symbol *));
    if (new_args == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to reallocate memory for arglist.\n");
        exit(EXIT_FAILURE);
    }
    list->args = new_args;
}

static void symtab_loclist_realloc(loclist *list) {
    list->capacity *= 2;
    symbol **new_locales = realloc(list->locales, list->capacity * sizeof(symbol *));
    if (new_locales == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to reallocate memory for loclist.\n");
        exit(EXIT_FAILURE);
    }
    list->locales = new_locales;
}

static void symtab_array_dim_realloc(symbol *array) {
    array->info.array.capacity *= 2;
    symbol **new_dims = realloc(array->info.array.dimensions, array->info.array.capacity * sizeof(symbol *));
    bool *new_computable = realloc(array->info.array.dim_computable, array->info.array.capacity * sizeof(bool));
    if (new_dims == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to reallocate memory for array dimensions.\n");
        exit(EXIT_FAILURE);
    }
    array->info.array.dimensions = new_dims;
    array->info.array.dim_computable = new_computable;
}

static void symtab_array_symbols_realloc(symbol *array) {
    array->info.array.symbols.capacity *= 2;
    symbol **new_symbols = realloc(array->info.array.symbols.symbols, array->info.array.symbols.capacity * sizeof(symbol *));
    if (new_symbols == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to reallocate memory for array symbols.\n");
        exit(EXIT_FAILURE);
    }
    array->info.array.symbols.symbols = new_symbols;
}

void symtab_func_add_iter(symbol *func, symbol *sym_iter, symbol *sym_label, quad *q)
{
    if (func->info.func.iterlist.size >= func->info.func.iterlist.capacity)
        symtab_iterlist_realloc(&func->info.func.iterlist);
    func->info.func.iterlist.iters[func->info.func.iterlist.size].sym_iter = sym_iter;
    func->info.func.iterlist.iters[func->info.func.iterlist.size].sym_label = sym_label;
    func->info.func.iterlist.iters[func->info.func.iterlist.size].quad_goto = q;
    func->info.func.iterlist.size++;
}

void symtab_func_add_to_stack_true(symbol *func, const int quad)
{
    if (func->info.func.stack_cond_true.size >= func->info.func.stack_cond_true.capacity)
        symtab_stack_cond_realloc(&func->info.func.stack_cond_true);
    func->info.func.stack_cond_true.quad_indexes[func->info.func.stack_cond_true.size] = quad;
    func->info.func.stack_cond_true.size++;
}

void symtab_func_add_to_stack_false(symbol *func, const int quad)
{
    if (func->info.func.stack_cond_false.size >= func->info.func.stack_cond_false.capacity)
        symtab_stack_cond_realloc(&func->info.func.stack_cond_false);
    func->info.func.stack_cond_false.quad_indexes[func->info.func.stack_cond_false.size] = quad;
    func->info.func.stack_cond_false.size++;
}

void symtab_func_add_cond_counter(symbol *func, const int cond_counter)
{
    if (func->info.func.stack_cond_counter.size >= func->info.func.stack_cond_counter.capacity)
        symtab_stack_int_realloc(&func->info.func.stack_cond_counter);
    func->info.func.stack_cond_counter.values[func->info.func.stack_cond_counter.size] = cond_counter;
    func->info.func.stack_cond_counter.size++;
}

void symtab_func_add_end_cond(symbol *func, const int end_cond)
{
    if (func->info.func.stack_end_cond.size >= func->info.func.stack_end_cond.capacity)
        symtab_stack_int_realloc(&func->info.func.stack_end_cond);
    func->info.func.stack_end_cond.values[func->info.func.stack_end_cond.size] = end_cond;
    func->info.func.stack_end_cond.size++;
}

void symtab_func_add_arg(symbol *func, const args_type type, symbol *arg)
{
    switch (type)
    {
    case ARGS_IN:
        if (func->info.func.args_in.size >= func->info.func.args_in.capacity)
            symtab_arglist_realloc(&func->info.func.args_in);
        func->info.func.args_in.args[func->info.func.args_in.size] = arg;
        func->info.func.args_in.size++;
        break;
    case ARGS_OUT:
        if (func->info.func.args_out.size >= func->info.func.args_out.capacity)
            symtab_arglist_realloc(&func->info.func.args_out);
        func->info.func.args_out.args[func->info.func.args_out.size] = arg;
        func->info.func.args_out.size++;
        break;
    case ARGS_INOUT:
        if (func->info.func.args_inout.size >= func->info.func.args_inout.capacity)
            symtab_arglist_realloc(&func->info.func.args_inout);
        func->info.func.args_inout.args[func->info.func.args_inout.size] = arg;
        func->info.func.args_inout.size++;
        break;
    }
}

void symtab_func_add_local(symbol *func, symbol *local)
{
    if (func->info.func.loclist.size >= func->info.func.loclist.capacity)
        symtab_loclist_realloc(&func->info.func.loclist);
    func->info.func.loclist.locales[func->info.func.loclist.size] = local;
    func->info.func.loclist.size++;
}

int symtab_func_get_bytes_for_stack(const symbol *func)
{
    int res = 4; // 4 octets pour le registre $ra
    for (int i = 0; i < func->info.func.args_in.size; i++)
        if (func->info.func.args_in.args[i]->type != VT_ARRAY)
            res += 4;
    return res;
}

void symtab_array_add_dimension(symbol *array, symbol *dim)
{
    if (array->info.array.size >= array->info.array.capacity)
        symtab_array_dim_realloc(array);
    array->info.array.dimensions[array->info.array.size] = dim;
    array->info.array.dim_computable[array->info.array.size] = false;
    array->info.array.size++;
}

/**
 * Permet de récupérer la taille totale en octets d'un tableau.
 * ATTENTION: Si la taille n'est pas connue, la méthode retournera -1.
 * Si la taille est connu c'est que le tableau ne dépend que de constantes.
 *
 * @param array le tableau dont on veut connaître la taille
 * @return la taille totale en octets du tableau ou -1 si la taille n'est pas connue.
 */
int symtab_array_get_size(const symbol *array)
{
    if (!array->info.array.known_size)
        return -1;

    int size = 4; // 4 octets pour chaque élément
    for (int i = 0; i < array->info.array.size; i++)
        size *= array->info.array.dimensions[i]->info.var.value.ival;
    return size;
}

bool symtab_array_all_dims_computable(const symbol *array)
{
    for (int i = 0; i < array->info.array.size; i++)
        if (!array->info.array.dim_computable[i])
            return false;
    return true;
}

/**
 * Check si le tableau a des dimensions qui sont dites complexes.
 * Une dimension est complexe si elle dépend d'une variable qui n'a pas été déclaré avec une constante.
 *
 * @param array le tableau qu'on veut vérifier
 * @return vrai si le tableau a au moins une dimension complexe, faux sinon
 */
bool symtab_array_has_complex_dim(const symbol *array)
{
    for (int i = 0; i < array->info.array.size; i++)
    {
        if (array->info.array.dimensions[i]->type == VT_CONSTANT_INT)
            continue;
        if (array->info.array.dimensions[i]->type == VT_INT && array->info.array.dimensions[i]->info.var.declared_with_const_value)
            continue;
        return true;
    }
    return false;
}

void symtab_array_add_symbols_with_value(symbol *array, symbol *sym)
{
    if (array->info.array.symbols.size >= array->info.array.symbols.capacity)
        symtab_array_symbols_realloc(array);
    array->info.array.symbols.symbols[array->info.array.symbols.size] = sym;
    array->info.array.symbols.size++;
}

bool symtab_array_symbols_with_value_present(const symbol *array, const symbol *sym)
{
    for (int i = 0; i < array->info.array.symbols.size; i++)
        if (array->info.array.symbols.symbols[i] == sym)
            return true;
    return false;
}

bool symtab_exists_only_in_in_args(const symbol* sym)
{
    for (int i = 0; i < st->size; i++)
    {
        if (st->symbols[i].type == VT_FUNCTION)
        {
            for (int j = 0; j < st->symbols[i].info.func.args_out.size; j++)
                if (st->symbols[i].info.func.args_out.args[j] == sym)
                    return false;
            for (int j = 0; j < st->symbols[i].info.func.args_inout.size; j++)
                if (st->symbols[i].info.func.args_inout.args[j] == sym)
                    return false;
        }
    }
    return true;
}

void symtab_print(void)
{
    printf("Symbol table: [%d]\n", st->size);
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
            printf("  [%3d] | %16s | %12s | ?\n", i, st->symbols[i].name, var_type_to_string(st->symbols[i].type));
            break;
        }
    }
}

void symtab_func_print_args(const symbol *func)
{
    printf("  - ARGS :\n");

    if (func->info.func.args_in.size == 0)
        printf("    %5s : NONE\n", "IN");
    else
    {
        printf("    %5s : [", "IN");
        for (int i = 0; i < func->info.func.args_in.size; i++)
        {
            if (i == func->info.func.args_in.size - 1)
                printf("%s (%s)]", func->info.func.args_in.args[i]->name, var_type_to_string(func->info.func.args_in.args[i]->type));
            else
                printf("%s (%s), ", func->info.func.args_in.args[i]->name, var_type_to_string(func->info.func.args_in.args[i]->type));
        }
        printf("\n");
    }

    if (func->info.func.args_out.size == 0)
        printf("    %5s : NONE\n", "OUT");
    else
    {
        printf("    %5s : [", "OUT");
        for (int i = 0; i < func->info.func.args_out.size; i++)
        {
            if (i == func->info.func.args_out.size - 1)
                printf("%s (%s)]", func->info.func.args_out.args[i]->name, var_type_to_string(func->info.func.args_out.args[i]->type));
            else
                printf("%s (%s),", func->info.func.args_out.args[i]->name, var_type_to_string(func->info.func.args_out.args[i]->type));
        }
        printf("\n");
    }

    if (func->info.func.args_inout.size == 0)
        printf("    %5s : NONE\n", "INOUT");
    else
    {
        printf("    %5s : [", "INOUT");
        for (int i = 0; i < func->info.func.args_inout.size; i++)
        {
            if (i == func->info.func.args_inout.size - 1)
                printf("%s (%s)]", func->info.func.args_inout.args[i]->name, var_type_to_string(func->info.func.args_inout.args[i]->type));
            else
                printf("%s (%s),", func->info.func.args_inout.args[i]->name, var_type_to_string(func->info.func.args_inout.args[i]->type));
        }
        printf("\n");
    }
}

void symtab_func_print_locales(const symbol *func)
{
    printf("  - LOCALES : ");
    if (func->info.func.loclist.size == 0)
        printf("NONE\n");
    else
    {
        printf("[");
        for (int i = 0; i < func->info.func.loclist.size; i++)
        {
            if (i == func->info.func.loclist.size - 1)
                printf("%s (%s)]\n", func->info.func.loclist.locales[i]->name, var_type_to_string(func->info.func.loclist.locales[i]->type));
            else
                printf("%s (%s), ", func->info.func.loclist.locales[i]->name, var_type_to_string(func->info.func.loclist.locales[i]->type));
        }
    }
}

void symtab_print_symbol_value(const symbol* sym)
{
    if (sym == NULL)
        printf("?");
    else
    {
        if (sym->type == VT_CONSTANT_INT)
            printf("%d", sym->info.var.value.ival);
        else if (sym->type == VT_CONSTANT_FLOAT)
            printf("%3f", sym->info.var.value.fval);
        else
            printf("%s", sym->name);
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
#if DEBUG
    for (int i = 0; i < c->nextquad; i++)
        if (c->quads[i].kind == QK_MSG)
            free(c->quads[i].debug_msg);
#endif
    free(c->quads);
    free(c);
}

void gencode(code *c, const quad_kind kind, symbol *s1, symbol *s2, symbol *s3)
{
    if (c->nextquad >= c->capacity)
    {
        c->capacity *= 2;
        c->quads = realloc(c->quads, c->capacity * sizeof(quad));
        if (c->quads == NULL)
        {
            fprintf(stderr, "Failed to reallocate memory for code quads.\n");
            exit(EXIT_FAILURE);
        }
    }

    c->quads[c->nextquad].kind = kind;
    c->quads[c->nextquad].s1 = s1;
    c->quads[c->nextquad].s2 = s2;
    c->quads[c->nextquad].s3 = s3;
    c->quads[c->nextquad].is_special = false;
    c->nextquad++;
}

void gencode_debug(code* c, const quad_kind kind, const char* debug_msg)
{
#if DEBUG
    if (c->nextquad >= c->capacity)
    {
        c->capacity *= 2;
        c->quads = realloc(c->quads, c->capacity * sizeof(quad));
        if (c->quads == NULL)
        {
            fprintf(stderr, "Failed to reallocate memory for code quads.\n");
            exit(EXIT_FAILURE);
        }
    }

    c->quads[c->nextquad].kind = kind;
    c->quads[c->nextquad].s1 = NULL;
    c->quads[c->nextquad].s2 = NULL;
    c->quads[c->nextquad].s3 = NULL;
    c->quads[c->nextquad].debug_msg = strdup(debug_msg);
    c->nextquad++;
#else
    (void)c;
    (void)kind;
    (void)debug_msg;
#endif
}

/**
 * Cette méthode permet de récupérer le quad pour l'attribut "s1" d'un symbole donné,
 * ce n'est qu'une comparaison de pointeur et non de valeur.
 *
 * @param c le code dans lequel chercher
 * @param s le symbol pour lequel chercher le quad
 * @return le quad correspondant à l'attribut "s1" du symbole donné
 */
quad *code_get_quad_arg1(const code *c, const symbol *s)
{
    for (int i = 0; i < c->nextquad; i++)
        if (c->quads[i].s1 == s)
            return &c->quads[i];
    return NULL;
}

int code_get_quad_arg1_index(const code *c, const symbol *s)
{
    for (int i = 0; i < c->nextquad; i++)
        if (c->quads[i].s1 == s)
            return i;
    return -1;
}

/**
 * Cette méthode permet d'insérer un élément à une position donnée dans le "code" et déplacer
 * tous les suivants.
 * Exemple :
 * [0] = A, [1] = B, [2] = C, [3] = D, [4] = E, [5] = F
 * code_insert_at(code, 4, 2) -> [0] = A, [1] = B, [2] = E, [3] = C, [4] = D, [5] = F
 *
 * @param c le code dans lequel insérer l'élément
 * @param index_element l'index de l'élément à déplacer
 * @param new_place la nouvelle position de l'élément
 */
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

void code_copy(code *c_dst, const code *c_src)
{
    if (c_dst == NULL || c_src == NULL || c_dst == c_src)
    {
        fprintf(stderr, "CODE COPY ERROR : c_dst == c_src or one of them is NULL\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < c_src->nextquad; i++)
        gencode(c_dst, c_src->quads[i].kind, c_src->quads[i].s1, c_src->quads[i].s2, c_src->quads[i].s3);
}

void code_print(const code* c)
{
    int stack_reserve_count = 0;
    int stack_restore_count = 0;
    printf("  - CODE : \n");
    for (int i = 0; i < c->nextquad; i++)
    {
        quad_print(&c->quads[i], i);
        if (c->quads[i].kind == QK_RESERVE_STACK)
            stack_reserve_count += c->quads[i].s1->info.var.value.ival;
        else if(c->quads[i].kind == QK_RESTORE_STACK)
            stack_restore_count += c->quads[i].s1->info.var.value.ival;
    }
    printf("    STACK RESERVE %d vs STACK RESTORE %d\n\n", stack_reserve_count, stack_restore_count);
}

void quad_print(const quad* q, const int index)
{
#if DEBUG
    if (q->kind == QK_MSG)
        printf("    [%3d] (%s, %s)\n", index, quad_kind_to_string(q->kind), q->debug_msg);
    else
    {
        printf("    [%3d] (", index);
        printf("%s, ", quad_kind_to_string(q->kind));
        symtab_print_symbol_value(q->s1);
        printf(", ");
        symtab_print_symbol_value(q->s2);
        printf(", ");
        symtab_print_symbol_value(q->s3);
        printf(") [%d]\n", q->is_special == true);
    }
#else
    printf("    [%3d] (", index);
    printf("%s, ", quad_kind_to_string(q->kind));
    symtab_print_symbol_value(q->s1);
    printf(", ");
    symtab_print_symbol_value(q->s2);
    printf(", ");
    symtab_print_symbol_value(q->s3);
    printf(") [%d]\n", q->is_special == true);
#endif
}

static void symtab_init_func(symbol *func)
{
    func->info.func.code = code_new();
    current_code = func->info.func.code;
    func->info.func.iterlist.size = 0;
    func->info.func.iterlist.capacity = SYM_FUNC_ITER_CAPACITY;
    func->info.func.cond_counter = 0;
    func->info.func.iterlist.iters = malloc(SYM_FUNC_ITER_CAPACITY * sizeof(iter));
    if (func->info.func.iterlist.iters == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function iterations.\n");
        exit(EXIT_FAILURE);
    }

    func->info.func.stack_cond_true.size = 0;
    func->info.func.stack_cond_true.capacity = SYM_FUNC_STACK_COND_CAPACITY;
    func->info.func.stack_cond_true.labels = malloc(SYM_FUNC_STACK_COND_CAPACITY * sizeof(symbol *));
    if (func->info.func.stack_cond_true.labels == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function stack_cond_true.\n");
        exit(EXIT_FAILURE);
    }
    func->info.func.stack_cond_true.quad_indexes = malloc(SYM_FUNC_STACK_COND_CAPACITY * sizeof(int));
    if (func->info.func.stack_cond_true.quad_indexes == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function stack_cond_true quad_indexes.\n");
        exit(EXIT_FAILURE);
    }
    func->info.func.stack_cond_false.size = 0;
    func->info.func.stack_cond_false.capacity = SYM_FUNC_STACK_COND_CAPACITY;
    func->info.func.stack_cond_false.labels = malloc(SYM_FUNC_STACK_COND_CAPACITY * sizeof(symbol *));
    if (func->info.func.stack_cond_false.labels == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function stack_cond_false.\n");
        exit(EXIT_FAILURE);
    }
    func->info.func.stack_cond_false.quad_indexes = malloc(SYM_FUNC_STACK_COND_CAPACITY * sizeof(int));
    if (func->info.func.stack_cond_false.quad_indexes == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function stack_cond_false quad_indexes.\n");
        exit(EXIT_FAILURE);
    }
    func->info.func.stack_cond_counter.size = 0;
    func->info.func.stack_cond_counter.capacity = SYM_FUNC_STACK_COND_CAPACITY;
    func->info.func.stack_cond_counter.values = malloc(SYM_FUNC_STACK_COND_CAPACITY * sizeof(int));
    if (func->info.func.stack_cond_counter.values == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function stack_cond_counter.\n");
        exit(EXIT_FAILURE);
    }
    func->info.func.stack_end_cond.size = 0;
    func->info.func.stack_end_cond.capacity = SYM_FUNC_STACK_COND_CAPACITY;
    func->info.func.stack_end_cond.values = malloc(SYM_FUNC_STACK_COND_CAPACITY * sizeof(int));
    if (func->info.func.stack_end_cond.values == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function stack_end_cond.\n");
        exit(EXIT_FAILURE);
    }

    func->info.func.args_in.capacity = SYM_FUNC_ARGS_CAPACITY;
    func->info.func.args_in.size = 0;
    func->info.func.args_in.args = malloc(SYM_FUNC_ARGS_CAPACITY * sizeof(symbol *));
    if (func->info.func.args_in.args == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function args_in.\n");
        exit(EXIT_FAILURE);
    }
    func->info.func.args_out.capacity = SYM_FUNC_ARGS_CAPACITY;
    func->info.func.args_out.size = 0;
    func->info.func.args_out.args = malloc(SYM_FUNC_ARGS_CAPACITY * sizeof(symbol *));
    if (func->info.func.args_out.args == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function args_out.\n");
        exit(EXIT_FAILURE);
    }
    func->info.func.args_inout.capacity = SYM_FUNC_ARGS_CAPACITY;
    func->info.func.args_inout.size = 0;
    func->info.func.args_inout.args = malloc(SYM_FUNC_ARGS_CAPACITY * sizeof(symbol *));
    if (func->info.func.args_inout.args == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function args_inout.\n");
        exit(EXIT_FAILURE);
    }

    func->info.func.loclist.capacity = SYM_FUNC_LOCALS_CAPACITY;
    func->info.func.loclist.size = 0;
    func->info.func.loclist.locales = malloc(SYM_FUNC_LOCALS_CAPACITY * sizeof(symbol *));
    if (func->info.func.loclist.locales == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for function loclist.\n");
        exit(EXIT_FAILURE);
    }
}

static void symtab_free_func(const symbol *func)
{
    code_free(func->info.func.code);
    free(func->info.func.iterlist.iters);
    free(func->info.func.stack_cond_true.labels);
    free(func->info.func.stack_cond_true.quad_indexes);
    free(func->info.func.stack_cond_false.labels);
    free(func->info.func.stack_cond_false.quad_indexes);
    free(func->info.func.stack_cond_counter.values);
    free(func->info.func.stack_end_cond.values);
    free(func->info.func.args_in.args);
    free(func->info.func.args_out.args);
    free(func->info.func.args_inout.args);
    free(func->info.func.loclist.locales);
}

static void symtab_init_array(symbol *array)
{
    array->info.array.size = 0;
    array->info.array.capacity = SYM_ARRAY_DIM_CAPACITY;
    array->info.array.dimensions = malloc(SYM_ARRAY_DIM_CAPACITY * sizeof(symbol *));
    array->info.array.known_size = true;
    array->info.array.allocated = false;
    if (array->info.array.dimensions == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for array dimensions.\n");
        exit(EXIT_FAILURE);
    }
    array->info.array.code_dimensions = malloc(SYM_ARRAY_DIM_CAPACITY * sizeof(code *));
    if (array->info.array.code_dimensions == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for array code_dimensions.\n");
        exit(EXIT_FAILURE);
    }
    array->info.array.dim_computable = malloc(SYM_ARRAY_DIM_CAPACITY * sizeof(bool));
    if (array->info.array.dim_computable == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for array dim_computable.\n");
        exit(EXIT_FAILURE);
    }
    array->info.array.symbols.capacity = SYM_ARRAY_SYMBOLS_CAPACITY;
    array->info.array.symbols.size = 0;
    array->info.array.symbols.symbols = malloc(SYM_ARRAY_SYMBOLS_CAPACITY * sizeof(symbol *));
    if (array->info.array.symbols.symbols == NULL)
    {
        fprintf(stderr, "SYMTAB_ERROR : Failed to allocate memory for array symbols.\n");
        exit(EXIT_FAILURE);
    }
}

void symtab_free_symbol(const symbol *sym)
{
    free(sym->name);
    switch (sym->type)
    {
    case VT_STRING:
        free(sym->info.var.value.sval);
        break;
    case VT_FUNCTION:
        symtab_free_func(sym);
        break;
    case VT_LABEL:
        free(sym->info.label);
        break;
    case VT_ARRAY:
        symtab_free_array(sym);
        break;
    }
}

static void symtab_free_array(const symbol *array)
{
    free(array->info.array.dimensions);
    for (int i = 0; i < array->info.array.size; i++)
        code_free(array->info.array.code_dimensions[i]);
    free(array->info.array.symbols.symbols);
    free(array->info.array.code_dimensions);
    free(array->info.array.dim_computable);
}
