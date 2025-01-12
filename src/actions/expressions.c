#include "expressions.h"

#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "declarations.h"
#include "functions.h"
#include "../error_logger.h"

#define SYMBOLS_TO_DELETE_INIT_CAPACITY 512
#define EXPR_CALLS_STACK_INIT_CAPACITY 32

#define BUFFER_STR_SIZE 32
#define CONSTANT_FORMAT "_cst%d_"
#define STR_FORMAT "_str%d_"

int str_counter = 1;
int constant_counter = 1;
int last_expr_quad_index = -1;
int expr_calls_bytes_counter_restore = 0;
int expr_calls_bytes_counter_reserve = 0;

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
static bool expr_invalid_op(const symbol* right, op_type op);
static var_type expr_determine_res_type(const symbol* left, op_type op, const symbol* right);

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

static bool call_if_function_and_check_if_need_to_restore(symbol** sym)
{
    if (*(sym) == NULL)
        return false;

    if ((*sym)->type == VT_FUNCTION)
    {
        expr_has_calls = true;
        if (expr_par_call_stack->size >= 1)
        {
            expr_has_at_least_one_call_par = true;
            expr_par_call_stack->layer_has_calls[expr_par_call_stack->size - 1] = true;
        }
        expr_has_calls_without_par |= expr_par_call_stack->size == 0;
        expr_calls_numbers++;
        call_function((*sym)->name);
        *sym = func_get_first_out_or_inout(*sym);
        return false;
    }

    if ((*sym)->type == VT_TEMP_INT && expr_has_calls)
    {
        return true;
    }

    return false;
}

static void call_if_functions_and_check_if_need_to_restore_left_right(symbol** left, symbol** right, bool* need_restore_left, bool* need_restore_right)
{
    bool has_calls = expr_has_calls;
    *need_restore_left |= call_if_function_and_check_if_need_to_restore(left);
    // S'il y a eu un changement entre ces deux booléens ce qu'il y a eu un appel de fonction
    if (has_calls != expr_has_calls)
    {
        if (right != NULL && ((*right)->type == VT_TEMP_INT || (*right)->type == VT_TEMP_FLOAT))
        {
            const int actual_quad_index = current_code->nextquad;
            const int index_tmp = code_get_quad_arg1_index(current_code, *right);
            gencode(current_code, QK_COPY_TO_STACK, *right, expr_int_new(0), NULL);
            code_insert_at(current_code, actual_quad_index, index_tmp + 1);
            *need_restore_right |= true;
        }
    }

    has_calls = expr_has_calls;
    *need_restore_right |= call_if_function_and_check_if_need_to_restore(right);
    // S'il y a eu un changement entre ces deux booléens ce qu'il y a eu un appel de fonction
    if (has_calls != expr_has_calls)
    {
        // Ici on rajoute un copy to stack du temporaire
        if (left != NULL && ((*left)->type == VT_TEMP_INT || (*left)->type == VT_TEMP_FLOAT))
        {
            const int actual_quad_index = current_code->nextquad;
            const int index_tmp = code_get_quad_arg1_index(current_code, *left);
            gencode(current_code, QK_COPY_TO_STACK,* left, expr_int_new(0), NULL);
            code_insert_at(current_code, actual_quad_index, index_tmp + 1);
            *need_restore_left |= true;
        }
    }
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
    if (can_simplify_expr(left, right))
        return simplify_expr(left, op, right);

    if (expr_invalid_op(right, op))
        return NULL;

    expr_numbers += (left != NULL) + (right != NULL);

    const var_type res_type = expr_determine_res_type(left, op, right);
    symbol* tmp = symtab_get_temp(res_type);
    symbol* tmp_left = NULL;
    symbol* tmp_right = NULL;
    bool need_restore_left = false;
    bool need_restore_right = false;

    call_if_functions_and_check_if_need_to_restore_left_right(&left, &right, &need_restore_left, &need_restore_right);

        if (left != NULL && left->type == VT_ARRAY_REF)
    {
        symbol* offset = symtab_get_temp(VT_TEMP_INT);
        gencode(current_code, QK_COMPUTE_ADDR_OFFSET, offset, left->info.array_ref.array, left->info.array_ref.index);
        symbol* tmp_array_ref_left = symtab_get_temp(VT_TEMP_FLOAT);
        gencode(current_code, QK_ADDR_GET_VALUE, tmp_array_ref_left, offset, NULL);
        left = tmp_array_ref_left;
    }
    if (right != NULL && right->type == VT_ARRAY_REF)
    {
        symbol* offset = symtab_get_temp(VT_TEMP_INT);
        gencode(current_code, QK_COMPUTE_ADDR_OFFSET, offset, right->info.array_ref.array, right->info.array_ref.index);
        symbol* tmp_array_ref_right = symtab_get_temp(VT_TEMP_FLOAT);
        gencode(current_code, QK_ADDR_GET_VALUE, tmp_array_ref_right, offset, NULL);
        right = tmp_array_ref_right;
    }

    if (need_restore_left)
    {
        tmp_left = symtab_get_temp(res_type);
        if (need_restore_right)
            gencode(current_code, QK_RESTORE_VAR_STACK, tmp_left, expr_int_new(4), NULL);
        else
            gencode(current_code, QK_RESTORE_VAR_STACK, tmp_left, expr_int_new(0), NULL);
    }
    if (need_restore_right)
    {
        tmp_right = symtab_get_temp(res_type);
        gencode(current_code, QK_RESTORE_VAR_STACK, tmp_right, expr_int_new(0), NULL);
    }

    if (op == OP_UMINUS)
    {
        // Ici on ajoute artificiellement un -1 pour pouvoir multiplier par -1
        symbol *minus_one = tmp->type == VT_TEMP_INT ? expr_int_new(-1) : expr_float_new(-1);
        gencode(current_code, op_type_to_quad_kind(OP_MULT), tmp, left, minus_one);
    }
    else
    {
        if (expr_has_calls)
        {
            if (tmp_left != NULL && tmp_right != NULL)
                gencode(current_code, op_type_to_quad_kind(op), tmp, tmp_left, tmp_right);
            else if (tmp_left != NULL)
                gencode(current_code, op_type_to_quad_kind(op), tmp, tmp_left, right);
            else if (tmp_right != NULL)
                gencode(current_code, op_type_to_quad_kind(op), tmp, left, tmp_right);
            else
                gencode(current_code, op_type_to_quad_kind(op), tmp, left, right);
        }
        else
        {
            gencode(current_code, op_type_to_quad_kind(op), tmp, left, right);
        }
    }

    if (tmp_left != NULL && expr_has_calls)
    {
        expr_calls_bytes_counter_restore += 4;
        gencode_debug(current_code, QK_MSG, "Restauration de la valeur de gauche (call)");
        gencode(current_code, QK_RESTORE_STACK, expr_int_new(4), NULL, NULL);
    }
    if (tmp_right != NULL && expr_has_calls)
    {
        expr_calls_bytes_counter_restore += 4;
        gencode_debug(current_code, QK_MSG, "Restauration de la valeur de droite (call)");
        gencode(current_code, QK_RESTORE_STACK, expr_int_new(4), NULL, NULL);
    }

    if (expr_has_calls)
    {
        last_expr_quad_index = current_code->nextquad;
        gencode(current_code, QK_COPY_TO_STACK, tmp, expr_int_new(0), NULL);
    }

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

void start_expr_par(void)
{
    if (expr_par_call_stack == NULL)
        expr_par_call_stack = expr_calls_stack_init();
    expr_calls_stack_push(expr_par_call_stack, current_code->nextquad);
    expr_has_par = true;
}

symbol *end_expr_par(symbol *sym)
{
    if (expr_par_call_stack->layer_has_calls[expr_par_call_stack->size - 1])
    {
        const int actual_quad_index = current_code->nextquad;
        const int index_to_place = expr_par_call_stack->indexes_start_expr[expr_par_call_stack->size - 1];
        expr_calls_bytes_counter_reserve += 4;
        gencode(current_code, QK_RESERVE_STACK, expr_int_new(4), NULL, NULL);
        if (last_expr_quad_index >= index_to_place)
            last_expr_quad_index++;
        code_insert_at(current_code, actual_quad_index, index_to_place);
    }
    expr_par_call_stack->size--;
    return sym;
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

static bool expr_is_out_int(const symbol* sym)
{
    if (sym == NULL || sym->type != VT_FUNCTION)
        return false;
    const symbol* out = func_get_first_out_or_inout(sym);
    return out != NULL && out->type == VT_INT;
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

static bool expr_invalid_op(const symbol* right, const op_type op)
{
    if (right == NULL)
        return false;

    switch (op)
    {
    case OP_MOD:
    case OP_DIV:
        if ((right->type == VT_CONSTANT_INT && right->info.var.value.ival == 0) ||
            (right->type == VT_CONSTANT_FLOAT && right->info.var.value.fval == 0.0f))
        {
            error_logger_add(ERR_DIV_BY_ZERO);
            return true;
        }
        break;
    }
    return false;
}

static var_type expr_determine_res_type(const symbol* left, const op_type op, const symbol* right)
{
    const bool left_int = expr_is_int(left) || expr_is_out_int(left);
    const bool right_int = expr_is_int(right) || expr_is_out_int(right);

    if (op == OP_UMINUS)
        return left_int ? VT_TEMP_INT : VT_TEMP_FLOAT;
    if (left_int != right_int)
        return VT_TEMP_FLOAT;

    return left_int ? VT_TEMP_INT : VT_TEMP_FLOAT;
}