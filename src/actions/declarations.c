#include "declarations.h"

#include <stddef.h>

#include "../symtab.h"
#include "../error_logger.h"

symbol* array_declared = NULL;
code* last_current_code = NULL;
code* new_current_code = NULL;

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

    if (from_loc)
        symtab_func_add_local(current_function, sym);
}

/**
 * Cette méthode est apellée dès qu'on connait le nom du tableau et ses dimensions donc juste après sa déclaration.
 * Le tableau devrait déjà existé dans la table des symboles et avoir ses dimensions.
 * Si il existe déjà et qu'il a déjà été taggé comme déclarée, une erreur est ajoutée.
 *
 * @param from_loc indique si la déclaration est faite depuis la partie "Loc"
 */
void declare_array(const bool from_loc)
{
    if (array_declared == NULL)
    {
        error_logger_add(ERR_ARRAY_NOT_DECLARED);
        return;
    }

    if (array_declared->has_already_been_declared)
    {
        error_logger_add(ERR_SYM_ALREADY_EXIST, array_declared->name);
        return;
    }

    array_declared->has_already_been_declared = from_loc;

    if (from_loc)
        symtab_func_add_local(current_function, array_declared);

    current_code = last_current_code;
    array_declared = NULL;
}

/**
 * Cette méthode est appelée juste avant de commencer la déclaration d'un tableau, dès qu'on connait son nom et
 * avant de connaitre ses dimensions.
 * Mets à jour la variable global array_declared avec le symbole du tableau.
 * Ici on sauvegarde le current code dans la variable global last_current_code pour pouvoir reswitch plus tard.
 *
 * @param id le nom du tableau
 */
void start_array_declaration(const char* id)
{
    last_current_code = current_code;
    array_declared = symtab_get_symbol(id);
    if (array_declared == NULL)
        array_declared = symtab_add_symbol(id, VT_ARRAY);
}

/**
 * Cette méthode est appelée juste avant de connaitre une dimension du tableau.
 * Elle permet de switch le current code pour que toutes les prochaines instructions soient générées
 * dans le code de la bonne dimension du tableau. En ayant pour objectif de générer un "code" pour chaque dimension.
 */
void start_dimension(void)
{
    if (array_declared == NULL)
    {
        error_logger_add(ERR_ARRAY_NOT_DECLARED);
        return;
    }
    array_declared->info.array.code_dimensions[array_declared->info.array.size] = code_new();
    current_code = array_declared->info.array.code_dimensions[array_declared->info.array.size];
}

/**
 * Cette méthode est appelée dès qu'on connait une dimension du tableau.
 * Elle ajoute la dimension au tableau grâce à la variable globale array_declared.
 *
 * @param dim la dimension à ajouter au tableau
 */
void add_dimension_to_array(symbol* dim)
{
    if (array_declared == NULL)
    {
        error_logger_add(ERR_ARRAY_NOT_DECLARED);
        return;
    }

    if (dim->type != VT_CONSTANT_INT && dim->type != VT_INT && dim->type != VT_TEMP_INT)
    {
        error_logger_add(ERR_ARRAY_DIM_TYPE_NOT_ALLOWED, array_declared->name, var_type_to_string(dim->type));
        return;
    }

    // Implicitement cette méthode fait un "array_declared->info.array.size++" ce qui permet à la méthode
    // start_dimension d'accéder à la bonne prochaine dimension.
    symtab_array_add_dimension(array_declared, dim);

    //TODO: si le tableau repose sur des VT_INT ou VT_TEMP_INT voir si les deux ne reposent que sur des VT_CONSTANT_INT
    // si c'est le cas le tableau est de taille connue, on pourrait le simplifier
    array_declared->info.array.known_size &= dim->type == VT_CONSTANT_INT;
}