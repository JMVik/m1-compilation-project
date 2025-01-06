#include "functions.h"

#include "../symtab.h"
#include "declarations.h"
#include "expressions.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define LABEL_LOOP_FORMAT "%s_loop%d"
#define END_LABEL_LOOP_FORMAT "%s_endloop%d"
#define LABEL_COND_TRUE_FORMAT "%s_condtrue%d"
#define LABEL_COND_FALSE_FORMAT "%s_condfalse%d"
#define LABEL_END_COND_FORMAT "%s_endcond%d"
#define LABEL_FORMAT "__lbl%d"

#define LABEL_BUFFER 128

int label_counter = 1;

/**
 * D�clare une fonction i.e. l'ajoute dans la table des symboles.
 *
 * @param id le nom de la fonction � d�clarer.
 */
void declare_function(const char *id)
{
    current_function = symtab_add_symbol(id, VT_FUNCTION);
    current_code = current_function->info.func.code;
}

/**
 * Termine la d�claration d'une fonction. Cette m�thode va g�n�rer les fins des boucles � savoir
 * le +1 pour chaque symbole d'it�ration et va ajouter le goto pour revenir au d�but de la boucle.
 * De plus, cette m�thode d�clare un label de fin de boucle pour chaque boucle.
 */
void end_declare_function(void)
{
    if (current_function->info.func.iterlist.size == 0)
        return;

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
}

/**
 * Cette m�thode est appel�e juste apr�s la d�claration de l'expression de d�part de la boucle.
 * Cette m�thode permet de sauvegarder l'index du "quad" courant pour pouvoir y revenir plus tard.
 */
void declare_expr_start_iteration(void)
{
    current_function->info.func.iterlist.iters[current_function->info.func.iterlist.size].index_quad_start_expr = current_code->nextquad;
}

/**
 * Cette m�thode est appel�e juste apr�s la d�claration de l'expression de fin de la boucle.
 * Elle permet de d�clarer le symbole de l'it�ration, de g�n�rer la label de d�but de boucle et de g�n�rer
 * la comparaison qui permet de savoir si on a fini la boucle.
 * On d�place l'assignation de l'expression de d�but de boucle et la d�claration de label � juste avant le d�but de la boucle.
 * Exemple :
 * [X  ] = Calcul de l'expression de d�part de la boucle avec sauvergarde dans le symbole de l'it�ration
 * [X+1] = D�claration du label de d�but de boucle
 * [X+2] = Calcul de l'expression de fin de la boucle
 * [X+3] = Comparaison entre le symbole de l'it�ration et l'expression de fin de la boucle
 *
 * @param id le symbole de l'it�ration.
 * @param s1 le symbole de d�part de la boucle.
 * @param s2 le symbole de fin de la boucle.
 */
void declare_iteration(const char *id, symbol *s1, symbol *s2)
{
    // D�finition du symbole de l'it�ration
    const int start_quad = current_function->info.func.iterlist.iters[current_function->info.func.iterlist.size].index_quad_start_expr;
    declare_variable_assign(id, s1);
    symbol *iter_var = symtab_get_symbol(id);
    code_insert_at(current_code, current_code->nextquad - 1, start_quad);

    // D�claration du label de d�but de boucle
    char buffer_name[LABEL_BUFFER] = {0};
    char buffer_label[LABEL_BUFFER] = {0};
    snprintf(buffer_name, sizeof(buffer_name), LABEL_FORMAT, label_counter++);
    snprintf(buffer_label, sizeof(buffer_label), LABEL_LOOP_FORMAT, current_function->name, current_function->info.func.iterlist.size);
    symbol *iter_label = symtab_add_symbol(buffer_name, VT_LABEL);
    iter_label->info.label = strdup(buffer_label);
    gencode(current_code, QK_LABEL, iter_label, NULL, NULL);
    const int last_quad = current_code->nextquad - 1;
    code_insert_at(current_code, last_quad, start_quad + 1);

    // Comparaison entre le symbole de l'it�ration et l'expression de fin de la boucle
    symtab_func_add_iter(current_function, iter_var, iter_label, &current_code->quads[current_code->nextquad]);
    gencode(current_code, QK_CMP_GT, iter_var, s2, NULL); // if iter_var > s2 goto NULL
}

/**
 * Cette m�thode est appel�e juste apr�s (left cmp right).
 * Elle permet de sauvegarder l'index du "quad" pour le goto si la condition est vraie et de
 * sauvegarder l'index du "quad" pour le goto si la condition est fausse.
 * Elle g�n�re aussi la condition avec un goto NULL et le goto NULL si la condition est fausse.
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
    symtab_func_add_to_stack_true(current_function, current_code->nextquad);
    gencode(current_code, cmp_type_to_quad_kind(cmp), left, right, NULL); // if left cmp right goto NULL
    symtab_func_add_to_stack_false(current_function, current_code->nextquad);
    gencode(current_code, QK_GOTO, NULL, NULL, NULL); // goto NULL
}

/**
 * Cette m�thode est appel�e juste avant la d�claration du bloc d'instruction concernant la partie "true" de
 * la condition.
 * Elle g�n�re le label de d�but de la partie "true" de la condition et le sauvegarde dans une pile.
 * Elle sauvegarde aussi le num�ro incr�mentale de la condition.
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
 * Cette m�thode est appel�e juste apr�s la d�claration du bloc d'instruction concernant la partie "true" de
 * la condition.
 * Elle d�pile l'index du "quad" qui permet d'obtenir le "gencode(left cmp right goto NULL)" et remplace le NULL par
 * le label de d�but de la partie "true" de la condition.
 * Elle sauvegarde aussi dans une pile l'index du "quad" qui permettra de sauter la partie "false" de la condition.
 *
 * @param bloc_instr_empty true si le bloc d'instruction pr�c�dent est vide, false sinon.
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
 * Cette m�thode est appel�e juste avant la d�claration du bloc d'instruction concernant la partie "false" de
 * la condition.
 * Elle d�clare le label de d�but de la partie "false" de la condition et le sauvegarde dans une pile.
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
 * Cette m�thode est appel�e juste apr�s la d�claration du bloc d'instruction concernant la partie "false" de la
 * condition.
 * Elle d�pile l'index du "quad" qui permet d'obtenir le "gencode(goto NULL)" utilis� dans le cas ou la condtion
 * est fausse et remplace le NULL par le label de d�but de la partie "false" de la condition.
 * Elle d�clare aussi un label de fin de condition qui sera utilis� dans le cas ou la condition est vraie.
 *
 * @param bloc_instr_empty true si le bloc d'instruction pr�c�dent est vide, false sinon.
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
 * Cette m�thode est appel�e juste avant la d�claration des arguments d'une fonction.
 * Elle permet de s�lectionner le type d'argument pour que les arguments d�clar�s apr�s soient de ce type.
 *
 * @param type le type d'argument qui va �tre d�clar�.
 */
void select_arglist_type(const args_type type)
{
    current_function->info.func.selected_args_type = type;
}

/**
 * Cette m�thode est appel� pour chaque d�claration d'un argument de type ID.
 * Elle va d�clarer la variable pour qu'elle soit ajout� � la table des symboles et va demander � ajouter
 * ce symbole aux arguments de la fonction courante.
 *
 * @param id l'id de l'argument
 */
void declare_argument(const char *id)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        declare_variable(id, false);
        sym = symtab_get_symbol(id);
    }
    symtab_func_add_arg(current_function, current_function->info.func.selected_args_type, sym);
}

void call_function(const char *id)
{
    symbol *sym = symtab_get_symbol(id);
    if (sym == NULL)
    {
        sym = symtab_add_symbol(id, VT_FUNCTION);
    }
    gencode(current_code, QK_CALL, sym, NULL, NULL);
}
