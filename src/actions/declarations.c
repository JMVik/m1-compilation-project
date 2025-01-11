#include "declarations.h"

#include <stddef.h>
#include <stdio.h>

#include "expressions.h"
#include "../symtab.h"
#include "../error_logger.h"

symbol *array_declared = NULL;
code *last_current_code = NULL;

int quad_index_start_instruction = -1;

bool expr_has_calls = false;
bool expr_has_par = false;
bool expr_has_calls_without_par = false;
bool expr_has_at_least_one_call_par = false;
expr_calls_stack* expr_par_call_stack = NULL;
int expr_numbers = 0;
int expr_calls_numbers = 0;

/**
 * Permet de déclarer une variable c'est à dire de l'ajouter dans la table des symboles si elle n'existe pas.
 * Si elle existe déjà et qu'elle a déjà été taggé comme déclarée, une erreur est ajoutée.
 * Par défaut, le type de variable est VT_INT.
 * Si le paramètre from_loc est "true", la variable est ajoutée dans la liste des variables locales de la fonction courante.
 *
 * @param id le nom de la variable à créer
 * @param from_loc indique si la déclaration est faite depuis la partie "Loc"
 */
void declare_variable(const char *id, const bool from_loc)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym != NULL)
    {
        if (sym->has_already_been_declared)
        {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
            return;
        }
        sym->has_already_been_declared = from_loc;
    }
    else
    {
        sym = symtab_add_symbol(id, VT_INT);
        sym->has_already_been_declared = from_loc;
    }

    if (from_loc)
        symtab_func_add_local(current_function, sym);
}

bool check_for_declared_with_value(const symbol *value)
{
    if (value == NULL)
        return false;

    if (value->type == VT_CONSTANT_INT || value->type == VT_CONSTANT_FLOAT)
        return true;

    if ((value->type == VT_FLOAT || value->type == VT_INT) && value->info.var.declared_with_const_value)
        return true;

    const quad *q = code_get_quad_arg1(current_code, value);
    if (q == NULL)
        return false;

    return q != NULL && check_for_declared_with_value(q->s2) && check_for_declared_with_value(q->s3);
}

/**
 * Permet de déclarer une variable avec une valeur.
 * Si elle existe déjà et qu'elle a déjà été taggé comme déclarée, une erreur est ajoutée.
 * Si le paramètre from_loc est "true", la variable est ajoutée dans la liste des variables locales de la fonction courante.
 *
 * @param id le nom de la variable à créer
 * @param value la valeur de la variable sous forme de symbole.
 * @param from_loc indique si la déclaration est faite depuis la partie "Loc"
 */
void declare_variable_assign(const char *id, symbol *value, const bool from_loc)
{
    symbol *sym = symtab_get_symbol(id);

    if (sym != NULL)
    {
        if (sym->has_already_been_declared)
        {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
            return;
        }
        gencode(current_code, QK_COPY, sym, value, NULL);
    }
    else
    {
        switch (value->type)
        {
        case VT_TEMP_INT:
        case VT_CONSTANT_INT:
        case VT_INT:
            sym = symtab_add_symbol(id, VT_INT);
            break;
        case VT_TEMP_FLOAT:
        case VT_CONSTANT_FLOAT:
        case VT_FLOAT:
            sym = symtab_add_symbol(id, VT_FLOAT);
            break;
        }

        gencode(current_code, QK_COPY, sym, value, NULL);
    }
    sym->has_already_been_declared = from_loc;

    // TODO: qu'est-ce qu'il se passe si la "value" est une constante float
    // et que la variable est utilisé pour les dimensions d'un tableau ?
    sym->info.var.declared_with_const_value = check_for_declared_with_value(value);

    if (from_loc)
        symtab_func_add_local(current_function, sym);
}

/**
 * Cette méthode est appelée dès qu'on connait le nom du tableau et ses dimensions donc juste après sa déclaration.
 * Le tableau devrait déjà existé dans la table des symboles et avoir ses dimensions.
 * Si il existe déjà et qu'il a déjà été taggé comme déclarée, une erreur est ajoutée.
 * Si toutes ces dimensions sont taggé comme "computable" alors on doit générer l'allocation du tableau.
 *
 * @param from_loc indique si la déclaration est faite depuis la partie "Loc"
 */
void declare_array(const bool from_loc)
{
    if (array_declared == NULL)
        return;

    if (array_declared->has_already_been_declared)
    {
        error_logger_add(ERR_SYM_ALREADY_EXIST, array_declared->name);
        return;
    }

    array_declared->has_already_been_declared = from_loc;

    if (from_loc)
        symtab_func_add_local(current_function, array_declared);

    // On re-switch sur le code précédent i.e. le code de la fonction
    current_code = last_current_code;

    if (symtab_array_all_dims_computable(array_declared))
        allocate_array(symtab_get_symbol(array_declared->name));

    array_declared = NULL;
}

/**
 * Cette méthode est appelée juste avant de commencer la déclaration d'un tableau, dès qu'on connait son nom et
 * avant de connaitre ses dimensions.
 * Mets à jour la variable global array_declared avec le symbole du tableau.
 * Ici on sauvegarde le current code dans la variable global last_current_code pour pouvoir re-switch plus tard.
 *
 * @param id le nom du tableau
 */
void start_array_declaration(const char *id)
{
    const symbol* tmp = symtab_get_symbol(id);
    last_current_code = current_code;
    if (tmp == NULL)
        array_declared = symtab_add_symbol(id, VT_ARRAY);
    else
    {
        if (tmp->type != VT_ARRAY)
        {
            error_logger_add(ERR_SYM_ALREADY_EXIST, id);
            return;
        }
    }
}

/**
 * Cette méthode est appelée juste avant de connaitre une dimension du tableau.
 * Elle permet de switch le current code pour que toutes les prochaines instructions soient générées
 * dans le code de la bonne dimension du tableau. En ayant pour objectif de générer un "code" pour chaque dimension.
 */
void start_dimension(void)
{
    if (array_declared == NULL)
        return;

    array_declared->info.array.code_dimensions[array_declared->info.array.size] = code_new();
    current_code = array_declared->info.array.code_dimensions[array_declared->info.array.size];
}

/**
 * Cette méthode est appelée dès qu'on connait une dimension du tableau.
 * Elle ajoute la dimension au tableau grâce à la variable globale array_declared.
 * Le paramètre "dim" est le symbole qui contient le résultat de l'expression de la dimension.
 *
 * @param dim la dimension à ajouter au tableau
 */
void add_dimension_to_array(symbol *dim)
{
    if (array_declared == NULL)
        return;

    if (dim->type != VT_CONSTANT_INT && dim->type != VT_INT && dim->type != VT_TEMP_INT)
    {
        error_logger_add(ERR_ARRAY_DIM_TYPE_NOT_ALLOWED, array_declared->name, var_type_to_string(dim->type));
        return;
    }

    // Implicitement cette méthode fait un "array_declared->info.array.size++" ce qui permet à la méthode
    // "start_dimension" d'accéder à la bonne prochaine dimension.
    symtab_array_add_dimension(array_declared, dim);

    // La taille du tableau est connu à l'avance si toutes les dimensions sont des constantes entières
    array_declared->info.array.known_size &= dim->type == VT_CONSTANT_INT;

    // Si la dimension est une variable qui a été déclaré avec une constante alors elle est calculable
    if ((dim->type == VT_INT && dim->info.var.declared_with_const_value) || dim->type == VT_CONSTANT_INT)
    {
        array_declared->info.array.dim_computable[array_declared->info.array.size - 1] = true;
        return;
    }

    // Si la dimension est une variable qui n'a pas été déclaré avec une constante pas besoin d'aller plus loin.
    if (dim->type == VT_INT && !dim->info.var.declared_with_const_value)
    {

        return;
    }

    // On sait qu'ici le code pour toute la dimension a été généré et mis dans
    // "array_declared->info.array.code_dimensions[array_declared->info.array.size - 1]"
    // On vérifie ici alors si les dimensions sont calculables et on met à jour le tableau en conséquence
    for (int i = 0; i < array_declared->info.array.size; i++)
    {
        const code *code_dim = array_declared->info.array.code_dimensions[i];
        bool dim_computable = true;
        for (int j = 0; j < code_dim->nextquad; j++)
        {
            // Ici s1 ne peut être qu'un VT_TEMP_INT et
            // s2 peut être un VT_INT ou VT_TEMP_INT ou VT_CONSTANT_INT pareil pour s3
            const quad *q = &code_dim->quads[j];

            const bool valid_s2 = q->s2->type == VT_INT && q->s2->info.var.declared_with_const_value || // Si c'est un entier déclaré avec une constante
                                  q->s2->type == VT_CONSTANT_INT ||                                     // Si c'est une constante
                                  q->s2->type == VT_TEMP_INT;                                           // Si c'est un temporaire on admet que c'est bon car un temporaire dépend forcément d'un j précédent

            const bool valid_s3 = q->s3 == NULL ||                                                        // Si il n'y a pas de s3 c'est bon
                                  (q->s3->type == VT_INT && q->s3->info.var.declared_with_const_value) || // Si c'est un entier décalré avec une constante
                                  q->s3->type == VT_CONSTANT_INT ||                                       // Si c'est une constante
                                  q->s3->type == VT_TEMP_INT;                                             // Si c'est un temporaire on admet que c'est bon car un temporaire dépend forcément d'un j précédent

            dim_computable &= valid_s2 && valid_s3;
            if (!dim_computable)
                break;
        }

        // Si ici dim_computable est toujours vrai alors la dimension est calculable, il faut donc la marquer comme telle
        array_declared->info.array.dim_computable[i] = dim_computable;
    }
}

/**
 * Permet d'allouer l'espace mémoire nécessaire pour le tableau.
 * @param sym_array le tableau à allouer
 */
void allocate_array(symbol *sym_array)
{
    if (sym_array->info.array.allocated)
    {
        warning_logger_add(WARN_ARRAY_ALREADY_ALLOCATED, sym_array->name);
        return;
    }

    sym_array->info.array.allocated = true;

    if (symtab_array_has_complex_dim(sym_array))
    {
        // On réserve de l'espace pour le calcul des dimensions
        gencode_debug(current_code, QK_MSG, "Reserve de l'espace pour le calcul des dimensions");
        gencode(current_code, QK_RESERVE_STACK, expr_int_new(4), NULL, NULL);
        // On met à 4 la valeur de départ de la valeur de la pile
        gencode(current_code, QK_COPY_TO_STACK, expr_int_new(4), expr_int_new(0), NULL);

        symbol *res = NULL;
        for (int i = 0; i < sym_array->info.array.size; i++)
        {
            code_copy(current_code, sym_array->info.array.code_dimensions[i]);
            // à partir d'ici le code pour la dimension doit se trouver dans le symbole "sym_array->info.array.dimensions[i]"
            // On récupère le contenu de la pile dans une variable temporaire
            symbol *tmp = expr_temp_new(VT_TEMP_INT);
            gencode(current_code, QK_RESTORE_VAR_STACK, tmp, expr_int_new(0), NULL);
            // On multiple le contenu de la pile par la dimension, res contient le résultat
            res = expr_op_new(tmp, OP_MULT, sym_array->info.array.dimensions[i]);
            // On sauvegarde le résultat dans la pile sauf si c'est la dernière dimension
            if (i != sym_array->info.array.size - 1)
                gencode(current_code, QK_COPY_TO_STACK, res, expr_int_new(0), NULL);
            // On indique juste ici que tmp n'est plus utilisé
            gencode(current_code, QK_TEMP_FREE, sym_array->info.array.dimensions[i], NULL, NULL);
        }

        gencode(current_code, QK_ALLOC_ARRAY, sym_array, res, NULL);
        gencode_debug(current_code, QK_MSG, "Restauration de l'espace pour le calcul des dimensions");
        gencode(current_code, QK_RESTORE_STACK, expr_int_new(4), NULL, NULL);
        return;
    }
    gencode(current_code, QK_ALLOC_ARRAY, sym_array, NULL, NULL);
}

/**
 * Cette méthode est appelée dès qu'on commence une instruction.
 * Elle permet de sauvegarder l'index du quad courant pour pouvoir le réutiliser plus tard.
 */
void start_instruction(void)
{
    quad_index_start_instruction = current_code->nextquad;
    expr_has_calls = false;
    expr_has_par = false;
    expr_has_calls_without_par = false;
    expr_has_at_least_one_call_par = false;
    expr_numbers = 0;
    expr_calls_numbers = 0;
    expr_calls_bytes_counter_restore = 0;
    expr_calls_bytes_counter_reserve = 0;
    if (expr_par_call_stack == NULL)
        expr_par_call_stack = expr_calls_stack_init();
}

void end_instruction(void)
{
    if (expr_has_calls)
    {
        current_code->quads[last_expr_quad_index].kind = QK_IGNORE;
        const int actual_index = current_code->nextquad;
        //TODO: pour l'exemple "Fact", il réserve 0 sur le stack je vais me péter le crâne à comprendre pourquoi
        gencode_debug(current_code, QK_MSG, "Reserve de l'espace pour les appels de fonctions");
#if DEBUG
        code_insert_at(current_code, actual_index, quad_index_start_instruction);
        gencode(current_code, QK_RESERVE_STACK, expr_int_new(expr_calls_bytes_counter_restore - expr_calls_bytes_counter_reserve), NULL, NULL);
        code_insert_at(current_code, actual_index + 1, quad_index_start_instruction + 1);
#else
        gencode(current_code, QK_RESERVE_STACK, expr_int_new(expr_calls_bytes_counter_restore - expr_calls_bytes_counter_reserve), NULL, NULL);
        code_insert_at(current_code, actual_index, quad_index_start_instruction);
#endif
    }
    if (expr_par_call_stack != NULL)
    {
        expr_calls_stack_free(expr_par_call_stack);
        expr_par_call_stack = NULL;
    }
}
