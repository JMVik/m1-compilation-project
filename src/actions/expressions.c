#include "expressions.h"

#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "functions.h"
#include "../error_logger.h"

#define SYMBOLS_TO_DELETE_INIT_CAPACITY 512

#define BUFFER_STR_SIZE 32
#define CONSTANT_FORMAT "_cst%d_"
#define STR_FORMAT "_str%d_"

int str_counter = 1;
int constant_counter = 1;

bool future_exprs_outside_loc = false;

typedef struct symbols_to_delete
{
    char **names;
    int size;
    int capacity;
} symbols_to_delete;

symbols_to_delete symbols_to_delete_list;

static bool can_simplify_expr(const symbol *left, const symbol *right);
static bool expr_is_int(const symbol *sym);
static symbol *simplify_expr(const symbol *left, op_type op, const symbol *right);
static void add_symbol_to_delete(const char *name);

symbol* expr_str_new(const char* str)
{
    symbol* sym = symtab_get_symbol_str_by_value(str);
    if (sym == NULL)
    {
        char buffer_name[BUFFER_STR_SIZE] = {0};
        snprintf(buffer_name, sizeof(buffer_name), STR_FORMAT, str_counter++);
        sym = symtab_add_symbol(buffer_name, VT_STRING);
        sym->info.var.value.sval = strdup(str);
    }
    return sym;
}

/**
 * Permet de récupérer un symbole à partir de son identifiant. S'il n'existe pas, on le crée avec par défaut le type
 * VT_INT. Si le paramètre future_exprs_outside_loc est vrai, on est donc dans un context hors LOC, on ne doit pas créé de nouveau symbole
 * et généré une erreur.
 *
 * @param id le nom du symbole
 * @return le symbole correspondant à l'identifiant.
 */
symbol *expr_var_new(const char *id)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        if (future_exprs_outside_loc)
        {
            error_logger_add(ERR_SYM_NOT_EXIST, id);
            return NULL;
        }
        sym = symtab_add_symbol(id, VT_INT);
    }
    return sym;
}

/**
 * Permet de générer un nouveau symbole qui contient une valeur entière et qui est ajouté
 * à la table des symboles avec le type VT_CONSTANT_INT.
 * Si un symbole avec cette valeur existe déjà, il est retourné.
 *
 * @param ival La valeur entière du symbole
 * @return Le symbole nouvellement créé
 */
symbol *expr_int_new(const int ival)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), CONSTANT_FORMAT, constant_counter++);
    symbol *sym = symtab_get_symbol_const_int_by_value(ival);
    if (sym == NULL)
        sym = symtab_add_symbol(buffer_name, VT_CONSTANT_INT);
    sym->info.var.value.ival = ival;
    return sym;
}

/**
 * Permet de générer un nouveau symbole qui contient une valeur entière et qui est ajouté à la table des symboles.
 * Ici on force la création d'un nouveau symbole même si un symbole avec cette valeur existe déjà.
 *
 * @param ival La valeur entière du symbole
 * @return Le symbole nouvellement créé
 */
symbol *expr_int_force_new(const int ival)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), CONSTANT_FORMAT, constant_counter++);
    symbol *sym = symtab_add_symbol(buffer_name, VT_CONSTANT_INT);
    sym->info.var.value.ival = ival;
    return sym;
}

/**
 * Permet de générer un nouveau symbole qui contient une valeur flottante et qui est ajouté
 * à la table des symboles avec le type VT_CONSTANT_FLOAT.
 * Si un symbole avec cette valeur existe déjà, il est retourné.
 *
 * @param fval La valeur flottante du symbole
 * @return le symbole nouvellement créé
 */
symbol *expr_float_new(const float fval)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), CONSTANT_FORMAT, constant_counter++);
    symbol *sym = symtab_get_symbol_const_float_by_value(fval);
    if (sym == NULL)
        sym = symtab_add_symbol(buffer_name, VT_CONSTANT_FLOAT);
    sym->info.var.value.fval = fval;
    return sym;
}

/**
 * Permet de générer un nouveau symbole qui contient une valeur flottante et qui est ajouté à la table des symboles.
 * Ici on force la création d'un nouveau symbole même si un symbole avec cette valeur existe déjà.
 *
 * @param fval La valeur flottante du symbole
 * @return Le symbole nouvellement créé
 */
symbol *expr_float_force_new(const float fval)
{
    char buffer_name[BUFFER_STR_SIZE] = {0};
    snprintf(buffer_name, sizeof(buffer_name), CONSTANT_FORMAT, constant_counter++);
    symbol *sym = symtab_add_symbol(buffer_name, VT_CONSTANT_FLOAT);
    sym->info.var.value.fval = fval;
    return sym;
}

/**
 * Permet de générer un nouveau symbole qui contient le résultat de left op right. Le type de ce
 * symbole sera soit VT_TEMP_INT ou VT_TEMP_FLOAT en fonction des types de left et right.
 *
 * @param left le symbole de gauche
 * @param op le type de l'opération
 * @param right le symbole de droite
 * @return le nouveau symbole qui contiendra le résultat de l'opération
 */
symbol *expr_op_new(symbol *left, const op_type op, symbol *right)
{
    if (left->type == VT_FUNCTION)
    {
        left = func_get_first_out_or_inout(left);
    }
    if (right != NULL && right->type == VT_FUNCTION)
    {
        right = func_get_first_out_or_inout(right);
    }

    if (can_simplify_expr(left, right))
    {
        return simplify_expr(left, op, right);
    }

    const bool left_int = expr_is_int(left);
    const bool right_int = expr_is_int(right);

    if (op == OP_UMINUS)
    {
        symbol *tmp = symtab_get_temp(left_int ? VT_TEMP_INT : VT_TEMP_FLOAT);

        // Ici on ajoute artificiellement un -1 pour pouvoir multiplier par -1
        symbol *minus_one;
        if (tmp->type == VT_TEMP_INT)
            minus_one = expr_int_new(-1);
        else
            minus_one = expr_float_new(-1);

        gencode(current_code, op_type_to_quad_kind(OP_MULT), tmp, left, minus_one);
        return tmp;
    }

    var_type res_type;
    if (left_int != right_int)
        res_type = VT_TEMP_FLOAT;
    else
        res_type = left_int ? VT_TEMP_INT : VT_TEMP_FLOAT;

    switch (op)
    {
    case OP_MOD:
    case OP_DIV:
        if ((right->type == VT_CONSTANT_INT && right->info.var.value.ival == 0) ||
            (right->type == VT_CONSTANT_FLOAT && right->info.var.value.fval == 0.0f))
        {
            error_logger_add(ERR_DIV_BY_ZERO);
            return NULL;
        }
        break;
    }

    symbol *tmp = symtab_get_temp(res_type);
    gencode(current_code, op_type_to_quad_kind(op), tmp, left, right);
    return tmp;
}

/**
 * Permet de créer un nouveau symbole temporaire qui sera ajouté à la table des symboles.
 *
 * @param type le type du symbole donc soit VT_TEMP_INT ou VT_TEMP_FLOAT
 * @return le nouveau symbole temporaire
 */
symbol *expr_temp_new(const var_type type)
{
    return symtab_get_temp(type);
}

void delete_useless_symbols(void)
{
    // Actuellement, la suppression des symboles inutiles ne fonctionnent pas parce que
    // le gencode a été fait en lui donnant un pointeur de symbole, donc si on supprime ce même
    // symbole, il pointe sur de la mémoire NULL. //TODO: A voir l'utilité de réellement le faire.
    for (int i = 0; i < symbols_to_delete_list.size; i++)
    {
        // symtab_delete_symbol_by_name(symbols_to_delete_list.names[i]);
        free(symbols_to_delete_list.names[i]);
    }
    free(symbols_to_delete_list.names);
    symbols_to_delete_list.names = NULL;
    symbols_to_delete_list.size = 0;
    symbols_to_delete_list.capacity = 0;
}

/**
 * Check si l'on peut simplifier le symbole retour grâce au symbole de gauche et de droite.
 * Il est possible de simplifier si les deux symboles sont des constantes, ou les deux sonts nuls
 * ce qui n'est pas censé arriver.
 *
 * @param left le symbole de gauche
 * @param right le symbole de droite
 * @return vrai si l'on peut simplifier l'expression, faux sinon
 */
static bool can_simplify_expr(const symbol *left, const symbol *right)
{
    return (left == NULL || left->type == VT_CONSTANT_INT || left->type == VT_CONSTANT_FLOAT) &&
           (right == NULL || right->type == VT_CONSTANT_INT || right->type == VT_CONSTANT_FLOAT);
}

/**
 * Permet de savoir le type du symbole est un entier.
 * Il l'est lorsque le symbole n'est pas NULL et que son type est VT_INT, VT_CONSTANT_INT ou VT_TEMP_INT.
 *
 * @param sym le symbole à tester
 * @return vrai si le symbole est un entier, faux sinon
 */
static bool expr_is_int(const symbol *sym)
{
    return sym != NULL && (sym->type == VT_INT || sym->type == VT_CONSTANT_INT || sym->type == VT_TEMP_INT);
}

/**
 * Cette méthode permet de simplifier une expression pour éviter de générer du code inutile.
 * Par exemple, si on a 2 + 3, on peut directement retourner 5.
 * à ce stade la on sait que left et right sont des soit des constantes soit NULL.
 *
 * @param left le symbole de gauche.
 * @param op le type de l'opération.
 * @param right le symbol de droite.
 * @return un nouveau symbole qui contient le résultat de l'opération.
 */
static symbol *simplify_expr(const symbol *left, const op_type op, const symbol *right)
{
    const bool left_int = expr_is_int(left);
    const bool right_int = expr_is_int(right);

    symbol *res = NULL;

    // Cas particulier on doit juste faire -left
    if (op == OP_UMINUS)
    {
        add_symbol_to_delete(left->name);
        if (left_int)
            res = expr_int_force_new(-left->info.var.value.ival);
        else
            res = expr_float_force_new(-left->info.var.value.fval);
    }
    else
    {
        add_symbol_to_delete(left->name);
        add_symbol_to_delete(right->name);
        switch (op)
        {
        case OP_PLUS:
            if (left_int && right_int)
                res = expr_int_force_new(left->info.var.value.ival + right->info.var.value.ival);
            else if (left_int && !right_int)
                res = expr_float_force_new((float)left->info.var.value.ival + right->info.var.value.fval);
            else if (!left_int && right_int)
                res = expr_float_force_new(left->info.var.value.fval + (float)right->info.var.value.ival);
            else
                res = expr_float_force_new(left->info.var.value.fval + right->info.var.value.fval);
            break;
        case OP_MINUS:
            if (left_int && right_int)
                res = expr_int_force_new(left->info.var.value.ival - right->info.var.value.ival);
            else if (left_int && !right_int)
                res = expr_float_force_new((float)left->info.var.value.ival - right->info.var.value.fval);
            else if (!left_int && right_int)
                res = expr_float_force_new(left->info.var.value.fval - (float)right->info.var.value.ival);
            else
                res = expr_float_force_new(left->info.var.value.fval - right->info.var.value.fval);
            break;
        case OP_MULT:
            if (left_int && right_int)
                res = expr_int_force_new(left->info.var.value.ival * right->info.var.value.ival);
            else if (left_int && !right_int)
                res = expr_float_force_new((float)left->info.var.value.ival * right->info.var.value.fval);
            else if (!left_int && right_int)
                res = expr_float_force_new(left->info.var.value.fval * (float)right->info.var.value.ival);
            else
                res = expr_float_force_new(left->info.var.value.fval * right->info.var.value.fval);
            break;
        case OP_DIV:
            if ((right_int && right->info.var.value.ival == 0) || (!right_int && right->info.var.value.fval == 0.0f))
            {
                error_logger_add(ERR_DIV_BY_ZERO);
                return NULL;
            }
            if (left_int && right_int)
                res = expr_int_force_new(left->info.var.value.ival / right->info.var.value.ival);
            else if (left_int && !right_int)
                res = expr_float_force_new((float)left->info.var.value.ival / right->info.var.value.fval);
            else if (!left_int && right_int)
                res = expr_float_force_new(left->info.var.value.fval / (float)right->info.var.value.ival);
            else
                res = expr_float_force_new(left->info.var.value.fval / right->info.var.value.fval);
            break;
        case OP_MOD:
            if (left_int && right_int)
                res = expr_int_force_new(left->info.var.value.ival % right->info.var.value.ival);
            else
            {
                error_logger_add(ERR_MOD_ON_FLOAT);
                return NULL;
            }
            break;
        }
    }

    return res;
}

static void add_symbol_to_delete(const char *name)
{
    if (symbols_to_delete_list.names == NULL)
    {
        symbols_to_delete_list.capacity = SYMBOLS_TO_DELETE_INIT_CAPACITY;
        symbols_to_delete_list.size = 0;
        symbols_to_delete_list.names = malloc(symbols_to_delete_list.capacity * sizeof(char *));
        if (symbols_to_delete_list.names == NULL)
        {
            fprintf(stderr, "MEMORY_ERROR : Failed to allocate memory for symbols_to_delete_list.\n");
            exit(EXIT_FAILURE);
        }
    }

    if (symbols_to_delete_list.size == symbols_to_delete_list.capacity)
    {
        symbols_to_delete_list.capacity *= 2;
        symbols_to_delete_list.names = realloc(symbols_to_delete_list.names, symbols_to_delete_list.capacity * sizeof(char *));
        if (symbols_to_delete_list.names == NULL)
        {
            fprintf(stderr, "MEMORY_ERROR : Failed to reallocate memory for symbols_to_delete_list.\n");
            exit(EXIT_FAILURE);
        }
    }

    symbols_to_delete_list.names[symbols_to_delete_list.size] = strdup(name);
    symbols_to_delete_list.size++;
}
