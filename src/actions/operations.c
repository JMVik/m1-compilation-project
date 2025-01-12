#include "operations.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "declarations.h"
#include "expressions.h"
#include "functions.h"
#include "../error_logger.h"

symbol *global_array_ref = NULL;
symbol *global_array_index_res = NULL;
int array_dim = 0;
int array_ref_counter = 0;

static bool check_if_dim_is_computable(symbol *sym_array, symbol *sym_maybe_used_for_dim, const code *code_dim);

/**
 * Cette méthode est appelée pour "ID OP E". Elle permet de récupérer le symbole correspondant à l'identifiant
 * "id" et de générer le code intermédiaire pour l'opération "id OP E".
 * Si le symbole n'existe pas dans la table des symboles, une erreur est ajoutée.
 *
 * @param id l'identifiant de la variable
 * @param op le type de l'opération
 * @param value la valeur de la partie droite de l'opération
 */
void handle_assign(const char *id, const op_type op, symbol *value)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }

    if (value != NULL)
    {
        if (value->type == VT_FUNCTION)
        {
            call_function(value->name);
            value = func_get_first_out_or_inout(value);
        }
        else if (value->type == VT_ARRAY)
        {
            // On récupère tmp_adresse = tab + index
            symbol* tmp_address = expr_temp_new(VT_TEMP_INT);
            gencode(current_code, QK_COMPUTE_ADDR_OFFSET, tmp_address, value->info.array_ref.array, value->info.array_ref.index);

            // On récupère tmp_value = tab[index]
            value = expr_temp_new(VT_TEMP_FLOAT);
            gencode(current_code, QK_ADDR_GET_VALUE, value, tmp_address, NULL);
        }
    }


    switch (op)
    {
    case OP_EQUAL: // id = value
        gencode(current_code, QK_COPY, sym, value, NULL);
        // Ici la variable est peut être utilisé pour les dimensions d'un tableau on doit alors mettre à jour le tableau
        check_alloc_array(sym);
        break;
    case OP_PLUS: // id += value <=> id = id + value
        gencode(current_code, QK_PLUS, sym, sym, value);
        break;
    case OP_MINUS: // id -= value <=> id = id - value
        gencode(current_code, QK_MINUS, sym, sym, value);
        break;
    case OP_MULT: // id *= value <=> id = id * value
        gencode(current_code, QK_MULT, sym, sym, value);
        break;
    case OP_DIV: // id /= value <=> id = id / value
        gencode(current_code, QK_DIV, sym, sym, value);
        break;
    case OP_MOD: // id %= value <=> id = id % value
        gencode(current_code, QK_MOD, sym, sym, value);
        break;
    }
}

void handle_assign_array(symbol *ref, const op_type op, symbol *value)
{
    if (ref == NULL || ref->type != VT_ARRAY_REF || ref->info.array_ref.array == NULL || ref->info.array_ref.index == NULL)
    {
        error_logger_add(ERR_ARRAY_REF_NOT_EXIST);
        return;
    }

    // On récupère le tableau référencé
    symbol *referenced_array = ref->info.array_ref.array;
    symbol *array_index = ref->info.array_ref.index;

    // On récupère tmp_adresse = tab + index
    symbol *tmp_address = expr_temp_new(VT_TEMP_INT);
    gencode(current_code, QK_COMPUTE_ADDR_OFFSET, tmp_address, referenced_array, array_index);

    // On récupère tmp_value = tab[index]
    symbol *tmp_value = expr_temp_new(VT_TEMP_FLOAT);
    gencode(current_code, QK_ADDR_GET_VALUE, tmp_value, tmp_address, NULL);

    switch (op)
    {
    case OP_EQUAL: // id = value
        if (value->type == VT_CONSTANT_INT || value->type == VT_TEMP_INT || value->type == VT_INT) {
            // On convertit directement la valeur entière en flottant
            gencode(current_code, QK_CONVERT_TO_FLOAT, tmp_value, value, NULL);
        } else {
            // La valeur est déjà un flottant, simple copie
            gencode(current_code, QK_COPY, tmp_value, value, NULL);
        }
        break;
    case OP_PLUS: // id += value <=> id = id + value
        gencode(current_code, QK_PLUS, tmp_value, tmp_value, value);
        break;
    case OP_MINUS: // id -= value <=> id = id - value
        gencode(current_code, QK_MINUS, tmp_value, tmp_value, value);
        break;
    case OP_MULT: // id *= value <=> id = id * value
        gencode(current_code, QK_MULT, tmp_value, tmp_value, value);
        break;
    case OP_DIV: // id /= value <=> id = id / value
        gencode(current_code, QK_DIV, tmp_value, tmp_value, value);
        break;
    case OP_MOD: // id %= value <=> id = id % value
        error_logger_add(ERR_MOD_ON_FLOAT);
        return;
    }

    gencode(current_code, QK_ADDR_SET_VALUE, tmp_value, tmp_address, NULL);
}

/**
 * Cette méthode est appelée juste avant la définition des index du tableau.
 * Ici on n'a pas encore générée le code intermédiaire pour les index du tableau.
 * Si le symbole n'existe pas dans la table des symboles, une erreur est ajoutée.
 * Cette méthode va demander l'ajout de 4 octets dans la pile pour pouvoir stocker l'index du tableau.
 *
 * @param id l'identifiant du tableau
 */
void start_array_ref(const char *id)
{
    symbol *array_sym = symtab_get_symbol(id);
    if (array_sym == NULL)
    {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }

    char ref_name[256];
    snprintf(ref_name, sizeof(ref_name), "_ref_%s_%d", id, array_ref_counter++);
    global_array_ref = symtab_add_symbol(ref_name, VT_ARRAY_REF);
    global_array_ref->info.array_ref.array = array_sym;
    global_array_ref->info.array_ref.index = NULL;

    gencode_debug(current_code, QK_MSG, "Reserve de l'espace pour l'index du tableau");
    // On demande de réserver 4 octets pour l'index du tableau
    gencode(current_code, QK_RESERVE_STACK, expr_int_new(4), NULL, NULL);
    // On met à 0 l'index du tableau donc 0($sp) = 0
    gencode(current_code, QK_COPY_TO_STACK, expr_int_new(0), expr_int_new(0), NULL);
}

/**
 * Cette méthode est appelée juste après la définition de tous les index du tableau.
 * Il faut alors qu'on retire les 4 octets de la pile qui ont été réservés pour l'index du tableau.
 * Ici le résultat du calcul de l'index est stocké dans la variable globale "global_array_index_res".
 *
 * @return le symbole qui contient le résultat de l'index du tableau
 */
symbol* finish_array_ref(void)
{
    symbol *array_sym = global_array_ref->info.array_ref.array;
    if (array_sym == NULL)
    {
        error_logger_add(ERR_ARRAY_REF_NOT_EXIST);
        return NULL;
    }

    if (array_dim < array_sym->info.array.size || array_dim > array_sym->info.array.size)
    {
        error_logger_add(ERR_ARRAY_DIM_MISMATCH, array_sym->name, array_sym->info.array.size, array_dim);
        array_dim = 0;
        return NULL;
    }

    global_array_ref->info.array_ref.index = global_array_index_res;

    gencode_debug(current_code, QK_MSG, "Restauration de l'espace pour l'index du tableau");
    gencode(current_code, QK_RESTORE_STACK, expr_int_new(4), NULL, NULL);
    array_dim = 0;

    return symtab_get_symbol(global_array_ref->name);
}

/**
 * Cette méthode est appelée après la définition de chaque index du tableau.
 * À ce stade la on a tous les "gencode" pour cet index du tableau.
 * L'objectif de cette méthode est de générer le code qui permet de calculer l'index final du tableau,
 * pour ce faire on doit prendre la variable dim_index et la multiplier par les dimensions du tableau, par
 * forcément toute.
 * Exemple : tableau[10][12][4][3] => admettons que l'on soit dans le contexte de dim_index = 12 (donc la 2ème dim)
 * on doit alors calculer dim_index * dimension 3 du tableau * dimension 4 du tableau et mettre le résultat dans la
 * partie de la pile qui nous a déjà été alloué.
 * Pour savoir à quel niveau de dimension on est on peut se servir de la variable array_dim qui est incrémenté à la fin
 * de cette méthode et reset lorsque l'"ARRAYREF" est fini.
 *
 * @param dim_index le symbol qui contient l'index de la dimension actuelle
 */
void compute_array_dim(symbol *dim_index)
{
    symbol *array_sym = global_array_ref->info.array_ref.array;
    if (dim_index->type == VT_CONSTANT_FLOAT || dim_index->type == VT_TEMP_FLOAT || dim_index->type == VT_FLOAT)
    {
        error_logger_add(ERR_ARRAY_INDEX_TYPE_NOT_ALLOWED, array_sym->name, var_type_to_string(dim_index->type));
        array_dim++;
        return;
    }

    if (array_dim > array_sym->info.array.size)
    {
        error_logger_add(ERR_ARRAY_DIM_MISMATCH, array_sym->name, array_sym->info.array.size, array_dim);
        array_dim++;
        return;
    }

    // Pour la dernière dimension on doit juste faire l'addition et on fini par une multiplication par 4 (taille d'un élément)
    if (array_dim == array_sym->info.array.size - 1)
    {
        symbol *tmp = expr_temp_new(VT_TEMP_INT);
        gencode(current_code, QK_RESTORE_VAR_STACK, tmp, expr_int_new(0), NULL);
        tmp = expr_op_new(tmp, OP_PLUS, dim_index);
        global_array_index_res = expr_op_new(tmp, OP_MULT, expr_int_new(4));
        current_code->quads[current_code->nextquad - 1].is_special = true;
    }
    else
    {
        symbol *res = dim_index;

        // On réserve de l'espace sur la pile pour faire le calcul de toutes les multiplications
        gencode(current_code, QK_RESERVE_STACK, expr_int_new(4), NULL, NULL);

        //  On parcourt toutes les dimensions à partir de array_dim + 1
        for (int i = array_dim + 1; i < array_sym->info.array.size; i++)
        {
            // On copie dans le code courant le code qui permet de générer la dimension i
            code_copy(current_code, array_sym->info.array.code_dimensions[i]);

            // Pour la première itération pas besoin de charger la valeur de la pile
            if (i == array_dim + 1)
            {
                // On multiplie dim_index par la dimension i
                res = expr_op_new(res, OP_MULT, array_sym->info.array.dimensions[i]);
                gencode(current_code, QK_COPY_TO_STACK, res, expr_int_new(0), NULL);
            }
            else
            {
                res = expr_temp_new(VT_TEMP_INT);
                gencode(current_code, QK_RESTORE_VAR_STACK, res, expr_int_new(0), NULL);
                res = expr_op_new(res, OP_MULT, array_sym->info.array.dimensions[i]);
                gencode(current_code, QK_COPY_TO_STACK, res, expr_int_new(0), NULL);
            }
            gencode(current_code, QK_TEMP_FREE, array_sym->info.array.dimensions[i], NULL, NULL);
        }

        res = expr_temp_new(VT_TEMP_INT);
        gencode(current_code, QK_RESTORE_VAR_STACK, res, expr_int_new(0), NULL);
        gencode_debug(current_code, QK_MSG, "Restore stack pour pour le calcul des dimensions");
        gencode(current_code, QK_RESTORE_STACK, expr_int_new(4), NULL, NULL);

        gencode_debug(current_code, QK_MSG, "Restore var pour stocker l'actuel valeur de la pile (calcul dim_index)");
        // On créé une variable temporaire pour stocker l'actuel valeur de la pile
        symbol *tmp = expr_temp_new(VT_TEMP_INT);
        gencode(current_code, QK_RESTORE_VAR_STACK, tmp, expr_int_new(0), NULL);

        // On ajoute le résultat de la multiplication à la valeur de la pile
        symbol *res2 = expr_op_new(tmp, OP_PLUS, res);
        gencode(current_code, QK_COPY_TO_STACK, res2, expr_int_new(0), NULL);
    }
    array_dim++;
}

/**
 * Cette méthode devrait etre appelée après la définition/read d'une variable. Elle permet
 * de vérifier que la variable tout justement changée n'est pas utilisée pour définition la taille d'un tableau.
 * Si c'est le cas, on doit vérifier si toutes les dimensions du tableau sont calculables et si c'est le cas
 * on alloue le tableau.
 *
 * @param sym_maybe_used_for_dim le symbole tout justement assigné
 */
void check_alloc_array(symbol *sym_maybe_used_for_dim)
{
    //TODO: peut être un warning ou une erreur je sais pas mais j'ai un peu la flemme de faire autrement
    //on check pas l'allocation d'un tableau pour les variables si elles dépassent du Main
    if (strcmp(current_function->name, "Main") != 0)
        return;

    for (int i = 0; i < st->size; i++)
    {
        if (st->symbols[i].type == VT_ARRAY)
        {
            symbol *sym_array = &st->symbols[i];
            bool all_dims_are_computable = true;
            for (int j = 0; j < sym_array->info.array.size; j++)
            {
                // La dimension de l'array est exactement le symbole, ce n'est peut être pas le cas
                if (sym_array->info.array.dimensions[j] == sym_maybe_used_for_dim)
                    sym_array->info.array.dim_computable[j] = true;
                else
                    sym_array->info.array.dim_computable[j] = check_if_dim_is_computable(sym_array, sym_maybe_used_for_dim, sym_array->info.array.code_dimensions[j]);

                all_dims_are_computable &= sym_array->info.array.dim_computable[j];
            }

            // Ici toutes les dimensions du tableau sont calculables on doit donc l'allouer
            if (all_dims_are_computable)
                allocate_array(sym_array);
        }
    }
}

symbol* expr_get_array_ref(symbol *array_ref)
{
    if (array_ref == NULL)
    {
        error_logger_add(ERR_SYM_NOT_EXIST, array_ref->name);
        return NULL;
    }
    return array_ref;
}

/**
 * Vérifie si une dimension est calculable pour un symbole donné (de type tableau).
 * Elle est calculable ssi toutes les variables utilisées pour la dimension sont soit des constantes entières,
 * soit des variables dont la valeur vient d'être assigné (cf paramètre sym_maybe_used_for_dim). La, ça devient
 * un peu casse tête.
 *
 * @param sym_array le tableau qu'on veut vérifier
 * @param sym_maybe_used_for_dim le symbole tout juste assigné
 * @param code_dim le code associé à la dimension
 * @return vrai si la dimension est calculable, faux sinon
 */
static bool check_if_dim_is_computable(symbol *sym_array, symbol *sym_maybe_used_for_dim, const code *code_dim)
{
    bool dim_computable = true;
    for (int i = 0; i < code_dim->nextquad; i++)
    {
        const quad *q = &code_dim->quads[i];
        if (q->s2 == sym_maybe_used_for_dim)
            symtab_array_add_symbols_with_value(sym_array, sym_maybe_used_for_dim);
        if (q->s3 == sym_maybe_used_for_dim)
            symtab_array_add_symbols_with_value(sym_array, sym_maybe_used_for_dim);

        const bool valid_s2 = (q->s2->type == VT_INT && symtab_array_symbols_with_value_present(sym_array, q->s2)) || // Si le symbole est une variable qui a été assigné
                              q->s2->type == VT_TEMP_INT ||                                                           // Si c'est un temporaire on admet que c'est bon car un temporaire dépend forcément d'un i précédent
                              q->s2->type == VT_CONSTANT_INT;

        const bool valid_s3 = q->s3 == NULL ||
                              (q->s3->type == VT_INT && symtab_array_symbols_with_value_present(sym_array, q->s3)) || // Si le symbole est une variable qui a été assigné
                              q->s3->type == VT_TEMP_INT ||                                                           // Si c'est un temporaire on admet que c'est bon car un temporaire dépend forcément d'un i précédent
                              q->s3->type == VT_CONSTANT_INT;

        dim_computable &= valid_s2 && valid_s3;
        if (!dim_computable)
            break;
    }
    return dim_computable;
}