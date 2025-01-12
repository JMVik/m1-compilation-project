#include "functions.h"

#include "../symtab.h"
#include "declarations.h"
#include "expressions.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "../error_logger.h"

#define LABEL_LOOP_FORMAT "%s_loop%d"
#define END_LABEL_LOOP_FORMAT "%s_endloop%d"
#define LABEL_COND_TRUE_FORMAT "%s_condtrue%d"
#define LABEL_COND_FALSE_FORMAT "%s_condfalse%d"
#define LABEL_END_COND_FORMAT "%s_endcond%d"
#define LABEL_FORMAT "__lbl%d"

#define LABEL_BUFFER 128

int label_counter = 1;

/**
 * Déclare une fonction i.e. l'ajoute dans la table des symboles.
 *
 * @param id le nom de la fonction à déclarer.
 */
void declare_function(const char *id)
{
    current_function = symtab_add_symbol(id, VT_FUNCTION);
    current_code = current_function->info.func.code;
}

/**
 * Cette méthode est appelée juste après la déclaration des variables locales d'une fonction.
 * Ici tous les arguments et les variables locales ont déjà été déclarés.
 * Cette méthode permet de réserver de la place sur la pile pour les arguments de type "IN" de la fonction.
 * ATTENTION : on réserve de la place sur la pile uniquement si la fonction courante n'est pas "Main".
 */
void end_declare_locales(void)
{
    // Ce paramètre permet de dire que toutes les prochaines générations d'expression sont faites en dehors de la partie LOC
    future_exprs_outside_loc = true;

    if (strcmp(current_function->name, "Main") == 0)
        return;

    // On réserve la place sur la pile
    symbol *reserve_stack = expr_int_new(symtab_func_get_bytes_for_stack(current_function));
    gencode_debug(current_code, QK_MSG, "Reserve de l'espace pour les variables locales");
    gencode(current_code, QK_RESERVE_STACK, reserve_stack, NULL, NULL);

    // On sauvegarde la valeur de $ra dans la pile, par défaut ce sera 0($sp)
    gencode(current_code, QK_SAVE_RA, NULL, NULL, NULL);

    // On sauvegarde toutes les variables "IN" dans la pile
    // TODO: ne pas le faire si la variable est tableau + warning ?
    for (int i = 0; i < current_function->info.func.args_in.size; i++)
    {
        symbol *arg = current_function->info.func.args_in.args[i];
        symbol *offset_stack = expr_int_new((i + 1) * 4);
        gencode(current_code, QK_COPY_TO_STACK, arg, offset_stack, NULL);
    }
}

/**
 * Termine la déclaration d'une fonction. Cette méthode va générer les fins des boucles à savoir
 * le +1 pour chaque symbole d'itération et va ajouter le goto pour revenir au début de la boucle.
 * De plus, cette méthode déclare un label de fin de boucle pour chaque boucle.
 * Cetté méthode va aussi remettre les variables "IN" et le registre $ra dans l'état initial et
 * va baisser la taille de pile puis va ajouter le retour de la fonction.
 */
void end_declare_function(void)
{
    // Ce paramètre permet de dire que toutes les prochaines générations d'expression sont faites dans la partie LOC
    future_exprs_outside_loc = false;

    // Petit hack pour pouvoir rédéfinir des variables locales dans une autre fonction avec des noms identiques
    for (int i = 0; i < current_function->info.func.loclist.size; i++)
        current_function->info.func.loclist.locales[i]->has_already_been_declared = false;

    // On ajoute +1 à chaque symbole d'itération et on ajoute le goto pour revenir au début de la boucle pour toutes les boucles
    char buffer_name[LABEL_BUFFER] = {0};
    char buffer_label[LABEL_BUFFER] = {0};
    const iterlist *current_function_iterlist = &current_function->info.func.iterlist;
    for (int i = current_function_iterlist->size - 1; i >= 0; i--)
    {
        const iter *current_iter = &current_function_iterlist->iters[i];
        gencode(current_code, QK_PLUS, current_iter->sym_iter, current_iter->sym_iter, expr_int_new(1));
        gencode(current_code, QK_GOTO, current_iter->sym_label, NULL, NULL);

        snprintf(buffer_label, sizeof(buffer_label), END_LABEL_LOOP_FORMAT, current_function->name, i);
        snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
        symbol *end_label = symtab_add_symbol(buffer_name, VT_LABEL);
        end_label->info.label = strdup(buffer_label);
        gencode(current_code, QK_LABEL, end_label, NULL, NULL);
        current_iter->quad_goto->s3 = end_label;
    }

    // On doit remettre les variables "IN" et le registre $ra dans l'état initial uniquement si la fonction n'est pas "Main"
    if (strcmp(current_function->name, "Main") == 0)
        return;

    gencode(current_code, QK_RESTORE_RA, NULL, NULL, NULL);
    for (int i = 0; i < current_function->info.func.args_in.size; i++)
    {
        symbol *arg = current_function->info.func.args_in.args[i];
        if (arg->type == VT_ARRAY) // Pas besoin si c'est un tableau
            continue;
        symbol *offset_stack = expr_int_new((i + 1) * 4);
        gencode(current_code, QK_RESTORE_VAR_STACK, arg, offset_stack, NULL);
    }
    symbol *reserve_stack = expr_int_new(symtab_func_get_bytes_for_stack(current_function));
    gencode_debug(current_code, QK_MSG, "Restauration de l'espace pour les variables locales");
    gencode(current_code, QK_RESTORE_STACK, reserve_stack, NULL, NULL);
    gencode(current_code, QK_RETURN, NULL, NULL, NULL);
}

/**
 * Cette méthode est appelée juste après la déclaration de l'expression de départ de la boucle.
 * Cette méthode permet de sauvegarder l'index du "quad" courant pour pouvoir y revenir plus tard.
 */
void declare_expr_start_iteration(void)
{
    current_function->info.func.iterlist.iters[current_function->info.func.iterlist.size].index_quad_start_expr = current_code->nextquad;
}

/**
 * Cette méthode est appelée juste aprés la déclaration de l'expression de fin de la boucle.
 * Elle permet de déclarer le symbole de l'itération, de générer la label de début de boucle et de générer
 * la comparaison qui permet de savoir si on a fini la boucle.
 * On déplace l'assignation de l'expression de début de boucle et la déclaration de label à juste avant le début de la boucle.
 * Exemple :
 * [X  ] = Calcul de l'expression de départ de la boucle avec sauvergarde dans le symbole de l'itération
 * [X+1] = Déclaration du label de début de boucle
 * [X+2] = Calcul de l'expression de fin de la boucle
 * [X+3] = Comparaison entre le symbole de l'itération et l'expression de fin de la boucle
 *
 * @param id le symbole de l'itération.
 * @param s1 le symbole de départ de la boucle.
 * @param s2 le symbole de fin de la boucle.
 */
void declare_iteration(const char *id, symbol *s1, symbol *s2)
{
    // Définition du symbole de l'itération
    const int start_quad = current_function->info.func.iterlist.iters[current_function->info.func.iterlist.size].index_quad_start_expr;
    declare_variable_assign(id, s1, true);

    symbol *iter_var = symtab_get_symbol(id);
    iter_var->has_already_been_declared = false; // Petit hack qui permet de dire que les symboles d'itérations n'ont pas déjà été déclaré
    code_insert_at(current_code, current_code->nextquad - 1, start_quad);

    // Déclaration du label de début de boucle
    char buffer_name[LABEL_BUFFER] = {0};
    char buffer_label[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    snprintf(buffer_label, sizeof(buffer_label), LABEL_LOOP_FORMAT, current_function->name, current_function->info.func.iterlist.size);
    symbol *iter_label = symtab_add_symbol(buffer_name, VT_LABEL);
    iter_label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, iter_label, NULL, NULL);
    const int last_quad = current_code->nextquad - 1;
    code_insert_at(current_code, last_quad, start_quad + 1);

    // Comparaison entre le symbole de l'itération et l'expression de fin de la boucle
    symtab_func_add_iter(current_function, iter_var, iter_label, &current_code->quads[current_code->nextquad]);
    gencode(current_code, QK_CMP_GT, iter_var, s2, NULL); // if iter_var > s2 goto NULL
}

/**
 * Cette méthode est appelée juste après (left cmp right).
 * Elle permet de sauvegarder l'index du "quad" pour le goto si la condition est vraie et de
 * sauvegarder l'index du "quad" pour le goto si la condition est fausse.
 * Elle génère aussi la condition avec un goto NULL et le goto NULL si la condition est fausse.
 * Exemple :
 * [X  ] = gencode(if left cmp right goto NULL)
 * [X+1] = gencode(goto NULL)
 *
 * @param left le symbole de gauche
 * @param cmp le type de comparaison
 * @param right le symbole de droite
 */
void declare_condition(symbol *left, const cmp_type cmp, symbol *right)
{
    // 1. Récupérer les valeurs des tableaux si nécessaire
    symbol *left_value = left;
    symbol *right_value = right;
    
    if (left->type == VT_ARRAY_REF) {
        // On récupère d'abord l'adresse
        symbol* tmp_address = expr_temp_new(VT_TEMP_INT);
        gencode(current_code, QK_COMPUTE_ADDR_OFFSET, tmp_address, left->info.array_ref.array, left->info.array_ref.index);
        
        // Puis la valeur à cette adresse
        symbol* tmp_value = expr_temp_new(VT_TEMP_FLOAT);
        gencode(current_code, QK_ADDR_GET_VALUE, tmp_value, tmp_address, NULL);
        left_value = tmp_value;
    }

    if (right->type == VT_ARRAY_REF) {
        // On procède de même pour la partie droite
        symbol* tmp_address = expr_temp_new(VT_TEMP_INT);
        gencode(current_code, QK_COMPUTE_ADDR_OFFSET, tmp_address, right->info.array_ref.array, right->info.array_ref.index);
        
        symbol* tmp_value = expr_temp_new(VT_TEMP_FLOAT);
        gencode(current_code, QK_ADDR_GET_VALUE, tmp_value, tmp_address, NULL);
        right_value = tmp_value;
    }

    // 2. Générer la comparaison avec les valeurs obtenues
    symtab_func_add_to_stack_true(current_function, current_code->nextquad);
    gencode(current_code, cmp_type_to_quad_kind(cmp), left_value, right_value, NULL);
    symtab_func_add_to_stack_false(current_function, current_code->nextquad);
    gencode(current_code, QK_GOTO, NULL, NULL, NULL);
}

/**
 * Cette méthode est appelée juste avant la déclaration du bloc d'instruction concernant la partie "true" de
 * la condition.
 * Elle génère le label de début de la partie "true" de la condition et le sauvegarde dans une pile.
 * Elle sauvegarde aussi le numéro incrémentale de la condition.
 */
void start_cond_true(void)
{
    char buffer_name[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    char buffer_label[LABEL_BUFFER] = {0};
    snprintf(buffer_label, sizeof(buffer_label), LABEL_COND_TRUE_FORMAT, current_function->name, current_function->info.func.cond_counter++);
    symbol *label = symtab_add_symbol(buffer_name, VT_LABEL);
    label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, label, NULL, NULL);
    current_function->info.func.stack_cond_true.labels[current_function->info.func.stack_cond_true.size - 1] = label;
    symtab_func_add_cond_counter(current_function, current_function->info.func.cond_counter - 1);
}

/**
 * Cette méthode est appelée juste après la déclaration du bloc d'instruction concernant la partie "true" de
 * la condition.
 * Elle dépile l'index du "quad" qui permet d'obtenir le "gencode(left cmp right goto NULL)" et remplace le NULL par
 * le label de début de la partie "true" de la condition.
 * Elle sauvegarde aussi dans une pile l'index du "quad" qui permettra de sauter la partie "false" de la condition.
 *
 * @param bloc_instr_empty true si le bloc d'instruction précédent est vide, false sinon.
 */
void finish_cond_true(bool bloc_instr_empty)
{
    // TODO: simplifier le code si le bloc d'instruction est vide
    const int quad_index = current_function->info.func.stack_cond_true.quad_indexes[--current_function->info.func.stack_cond_true.size];
    current_code->quads[quad_index].s3 = current_function->info.func.stack_cond_true.labels[current_function->info.func.stack_cond_true.size];
    symtab_func_add_end_cond(current_function, current_code->nextquad);
    gencode(current_code, QK_GOTO, NULL, NULL, NULL);
}

/**
 * Cette méthode est appelée juste avant la déclaration du bloc d'instruction concernant la partie "false" de
 * la condition.
 * Elle déclare le label de début de la partie "false" de la condition et le sauvegarde dans une pile.
 */
void start_cond_false(void)
{
    char buffer_name[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    char buffer_label[LABEL_BUFFER] = {0};
    const int condcounter = current_function->info.func.stack_cond_counter.values[current_function->info.func.stack_cond_counter.size - 1];
    snprintf(buffer_label, sizeof(buffer_label), LABEL_COND_FALSE_FORMAT, current_function->name, condcounter);
    symbol *label = symtab_add_symbol(buffer_name, VT_LABEL);
    label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, label, NULL, NULL);
    current_function->info.func.stack_cond_false.labels[current_function->info.func.stack_cond_false.size - 1] = label;
}

/**
 * Cette méthode est appelée juste aprés la déclaration du bloc d'instruction concernant la partie "false" de la
 * condition.
 * Elle dépile l'index du "quad" qui permet d'obtenir le "gencode(goto NULL)" utilisé dans le cas ou la condtion
 * est fausse et remplace le NULL par le label de début de la partie "false" de la condition.
 * Elle déclare aussi un label de fin de condition qui sera utilisé dans le cas ou la condition est vraie.
 *
 * @param bloc_instr_empty true si le bloc d'instruction précédent est vide, false sinon.
 */
void finish_cond_false(bool bloc_instr_empty)
{
    // TODO: simplifier le code si le bloc d'instruction est vide
    int quad_index = current_function->info.func.stack_cond_false.quad_indexes[--current_function->info.func.stack_cond_false.size];
    current_code->quads[quad_index].s1 = current_function->info.func.stack_cond_false.labels[current_function->info.func.stack_cond_false.size];

    char buffer_name[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    char buffer_label[LABEL_BUFFER] = {0};
    const int condcounter = current_function->info.func.stack_cond_counter.values[--current_function->info.func.stack_cond_counter.size];
    snprintf(buffer_label, sizeof(buffer_label), LABEL_END_COND_FORMAT, current_function->name, condcounter);
    symbol *end_label = symtab_add_symbol(buffer_name, VT_LABEL);
    end_label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, end_label, NULL, NULL);

    quad_index = current_function->info.func.stack_end_cond.values[--current_function->info.func.stack_end_cond.size];
    current_code->quads[quad_index].s1 = end_label;
}

/**
 * Cette méthode est appelée juste avant la déclaration des arguments d'une fonction.
 * Elle permet de sélectionner le type d'argument pour que les arguments déclarés après soient de ce type.
 *
 * @param type le type d'argument qui va être déclaré.
 */
void select_arglist_type(const args_type type)
{
    current_function->info.func.selected_args_type = type;
}

/**
 * Cette méthode est appelée pour chaque déclaration d'un argument de type id.
 * Elle va déclarer la variable pour qu'elle soit ajouté à la table des symboles et va demander à ajouter
 * ce symbole aux arguments de la fonction courante.
 *
 * @param id l'id de l'argument
 */
void declare_argument(const char *id)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym != NULL && current_function->info.func.selected_args_type == ARGS_OUT && !symtab_exists_only_in_in_args(sym))
    {
        symtab_func_add_arg(current_function, current_function->info.func.selected_args_type, sym);
        error_logger_add(ERR_SYM_ALREADY_EXIST, id);
        return;
    }

    if (sym == NULL)
    {
        declare_variable(id, false);
        sym = symtab_get_symbol(id);
    }
    symtab_func_add_arg(current_function, current_function->info.func.selected_args_type, sym);
    if (sym->type == VT_ARRAY)
        declare_array(false);
}

/**
 * Cette méthode est appelée pour chaque call de fonction.
 * Elle va généré le code pour appeler la fonction si le symbole existe, sinon elle va ajouter une erreur.
 *
 * @param id le nom de la fonction à appeler.
 */
void call_function(const char *id)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        error_logger_add(ERR_FUNC_NEVER_DECLARED, id);
        return;
    }
    gencode(current_code, QK_CALL, sym, NULL, NULL);
}

/**
* Cette fonction permet d'obtenir le premier argument out de la fonction. S'il y en a plusieurs,
* ajoute un warning. S'il n'y en a pas, elle prend le premier argument inout de la fonction.
* Et rebelote, s'il y en a plusieurs, ajoute un warning. Si rien n'est trouvé, ajoute une erreur
* car la fonction n'a pas de retour et return NULL.
*
* @param func la fonction dont on veut récupérer le premier "out" ou "inout"
* @return le premier argument "out" ou "inout" de la fonction ou NULL s'il n'y en a pas
*/
symbol* func_get_first_out_or_inout(const symbol *func)
{
    if (func->info.func.args_out.size > 1)
    {
        warning_logger_add(WARN_FUNC_MULTIPLE_OUT, func->name);
        return func->info.func.args_out.args[0];
    }
    if (func->info.func.args_out.size == 1)
    {
        return func->info.func.args_out.args[0];
    }

    if (func->info.func.args_inout.size > 1)
    {
        warning_logger_add(WARN_FUNC_MULTIPLE_OUT, func->name);
        return func->info.func.args_inout.args[0];
    }
    if (func->info.func.args_inout.size == 1)
    {
        return func->info.func.args_inout.args[0];
    }

    error_logger_add(ERR_FUNC_HAS_NO_RETURN, func->name);
    return NULL;
}

/**
 * Cette méthode est appelée à la fin de la déclaration du programme.
 * Elle permet de clean certaines choses dont les symboles inutiles.
 */
void end_program_declaration(void)
{
    delete_useless_symbols();
}