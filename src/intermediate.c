#include "intermediate.h"

#include <stdio.h>
#include <stdlib.h>

#include "mips.h"
#include "symtab.h"
#include "temp.h"

code *code_generating = NULL;
int next_tmp_int_reg = 0;
int next_tmp_float_reg = 0;
int next_tmp_special_int_reg = 0;

static void add_data(void);
static void generate_functions(void);
static void generate_code(void);
static void generate_copy(const quad *q);
static void generate_copy_i(const quad *q);
static void generate_copy_f(const quad *q);
static void generate_copy_reg_f(const quad *q);
static void generate_call_print(const quad *q);
static void generate_call_read(const quad *q);
static void generate_operation(const quad *q);
static void generate_operation_i(const quad *q);
static void generate_operation_symbol_i(const char *reg, const symbol *sym);
static void generate_operation_f(const quad *q);
static void generate_operation_symbol_f(const char *reg, const symbol *sym);
static void generate_comparison(const quad *q);
static void generate_comparison_i(const quad *q);
static void generate_comparison_f(const quad *q);
static void generate_save_to_stack(const quad *q);
static void generate_restore_var_from_stack(const quad *q);
static void generate_compute_addr_offset(const quad *q);
static void generate_addr_get_value(const quad *q);
static void generate_addr_set_value(const quad *q);
static void generate_alloc_array(const quad *q);
static void generate_init_array_zero(const symbol* array, const char* size_reg);
static void generate_convert_to_float(const quad *q);

void generate_mips(const char *filename)
{
    temp_reg_create();
    mips_create_output();

    add_data();
    generate_functions();

    mips_write_to_file(filename);
    mips_free();
    temp_reg_free();
}

static void add_data(void)
{
    char value_buffer[16] = {0};
    for (int i = 0; i < st->size; i++)
    {
        const symbol *sym = &st->symbols[i];
        switch (sym->type)
        {
        case VT_STRING:
            mips_add_data(sym->name, ".asciiz", sym->info.var.value.sval);
            break;
        case VT_INT:
            mips_add_data(sym->name, ".word", "0");
            break;
        case VT_FLOAT:
            mips_add_data(sym->name, ".float", "0.0");
            break;
        case VT_ARRAY:
            if (sym->info.array.known_size)
            {
                snprintf(value_buffer, sizeof(value_buffer), "%d", symtab_array_get_size(sym));
                mips_add_data_special(sym->name, ".space", value_buffer, ".align 2");
            }
            else
                mips_add_data_special(sym->name, ".word", "0", ".align 2");
        }
    }
}

static void generate_functions(void)
{
#if DEBUG
    symtab_print();
#endif
    int size = 0;
    symbol *funcs = symtab_get_func_symbols(&size);
    for (int i = 0; i < size; i++)
    {
        mips_add_function(funcs[i].name);
        mips_set_current_function(funcs[i].name);
        code_generating = funcs[i].info.func.code;
#if DEBUG
        printf("Function %s : \n", funcs[i].name);
        symtab_func_print_args(&funcs[i]);
        symtab_func_print_locales(&funcs[i]);
        code_print(code_generating);
#endif
        generate_code();
    }
    free(funcs);
}

static void generate_code(void)
{
    for (int i = 0; i < code_generating->nextquad; i++)
    {
        const quad *q = &code_generating->quads[i];
        switch (q->kind)
        {
        case QK_CALLPRINTSTR:
            mips_print_str(q->s1->name, !q->s1->is_print_with_newline);
            break;
        case QK_COPY:
            generate_copy(q);
            break;
        case QK_CALLPRINT:
            generate_call_print(q);
            break;
        case QK_CALLREAD:
            generate_call_read(q);
            break;
        case QK_CALL:
            mips_call_function(q->s1->name);
            break;
        case QK_RESERVE_STACK:
            mips_reserve_stack(q->s1->info.var.value.ival);
            break;
        case QK_RESTORE_RA:
            mips_restore_ra();
            break;
        case QK_SAVE_RA:
            mips_save_ra();
            break;
        case QK_COPY_TO_STACK:
            generate_save_to_stack(q);
            break;
        case QK_RESTORE_VAR_STACK:
            generate_restore_var_from_stack(q);
            break;
        case QK_RESTORE_STACK:
            mips_restore_stack(q->s1->info.var.value.ival);
            break;
        case QK_RETURN:
            mips_add_return();
            break;
        case QK_MINUS:
        case QK_PLUS:
        case QK_MOD:
        case QK_DIV:
        case QK_MULT:
            generate_operation(q);
            break;
        case QK_LABEL:
            mips_declare_label(q->s1->info.label);
            break;
        case QK_CMP_GT:
        case QK_CMP_GE:
        case QK_CMP_LT:
        case QK_CMP_LE:
        case QK_CMP_EQ:
        case QK_CMP_NE:
            generate_comparison(q);
            break;
        case QK_GOTO:
            mips_jump_to_label(q->s1->info.label);
            break;
        case QK_COMPUTE_ADDR_OFFSET:
            generate_compute_addr_offset(q);
            break;
        case QK_ADDR_GET_VALUE:
            generate_addr_get_value(q);
            break;
        case QK_ADDR_SET_VALUE:
            generate_addr_set_value(q);
            break;
        case QK_ALLOC_ARRAY:
            generate_alloc_array(q);
            break;
        case QK_TEMP_FREE:
            temp_reg_delete(q->s1->name);
            break;
        case QK_CONVERT_TO_FLOAT:
            generate_convert_to_float(q);
            break;
        }
    }
}

static void generate_copy(const quad *q)
{
    switch (q->s1->type)
    {
    case VT_INT:
        generate_copy_i(q);
        break;
    case VT_FLOAT:
        generate_copy_f(q);
        break;
    case VT_TEMP_FLOAT:
        generate_copy_reg_f(q);
        break;
    }
}

static void generate_copy_i(const quad *q)
{
    const char *reg = "$t0";

    switch (q->s2->type)
    {
    case VT_CONSTANT_INT:
        mips_assign_reg_i(reg, q->s2->info.var.value.ival);
        break;
    case VT_INT:
        mips_load_from_var_i(reg, q->s2->name);
        break;
    case VT_TEMP_INT:
        mips_move_i(reg, temp_reg_get(q->s2->name));
        break;
    case VT_CONSTANT_FLOAT:
        mips_assign_reg_i(reg, (int)q->s2->info.var.value.fval);
        break;
    case VT_TEMP_FLOAT:
        mips_convert_float_to_int(temp_reg_get(q->s2->name), reg);
        break;
    }
    mips_save_reg_to_var_i(reg, q->s1->name);
}

static void generate_copy_f(const quad *q)
{
    const char *reg = "$f0";

    switch (q->s2->type)
    {
    case VT_CONSTANT_FLOAT:
        mips_assign_reg_f(reg, q->s2->info.var.value.fval);
        break;
    case VT_FLOAT:
        mips_load_from_var_f(reg, q->s2->name);
        break;
    case VT_TEMP_FLOAT:
        mips_move_f(reg, temp_reg_get(q->s2->name));
        break;
    case VT_CONSTANT_INT:
        mips_assign_reg_f(reg, (float)q->s2->info.var.value.ival);
        break;
    case VT_TEMP_INT:
        mips_convert_int_to_float(temp_reg_get(q->s2->name), reg);
        break;
    }
    mips_save_reg_to_var_f(reg, q->s1->name);
}

static void generate_copy_reg_f(const quad *q)
{
    switch (q->s2->type)
    {
    case VT_CONSTANT_FLOAT:
        mips_assign_reg_f(temp_reg_get(q->s1->name), q->s2->info.var.value.fval);
        break;
    case VT_TEMP_FLOAT:
        mips_move_f(temp_reg_get(q->s1->name), temp_reg_get(q->s2->name));
        break;
    }
}

void generate_call_print(const quad *q)
{
    switch (q->s1->type)
    {
    case VT_INT:
        mips_print_id_i(q->s1->name);
        break;
    case VT_FLOAT:
        mips_print_id_f(q->s1->name);
        break;
    case VT_TEMP_FLOAT:
        mips_print_reg_f(temp_reg_get(q->s1->name), !q->s1->is_print_with_newline);
        break;
    }
}

void generate_call_read(const quad *q)
{
    switch (q->s1->type)
    {
    case VT_INT:
        mips_read_var_i(q->s1->name);
        break;
    case VT_FLOAT:
        mips_read_var_f(q->s1->name);
        break;
    }
}

static void generate_operation(const quad *q)
{
    switch (q->s1->type)
    {
    case VT_INT:
    case VT_TEMP_INT:
        generate_operation_i(q);
        break;
    case VT_FLOAT:
    case VT_TEMP_FLOAT:
        generate_operation_f(q);
        break;
    }
}

static void generate_operation_i(const quad *q)
{
    const char *reg_left = "$t8";
    const char *reg_right = "$t9";

    char reg_dst[16] = {0};
    if (q->is_special)
    {
        snprintf(reg_dst, sizeof(reg_dst), "$s%d", next_tmp_special_int_reg);
        next_tmp_special_int_reg = (next_tmp_special_int_reg + 1) % 8;
    }
    else
    {
        snprintf(reg_dst, sizeof(reg_dst), "$t%d", next_tmp_int_reg);
        next_tmp_int_reg = (next_tmp_int_reg + 1) % 8;
    }

    generate_operation_symbol_i(reg_left, q->s2);
    generate_operation_symbol_i(reg_right, q->s3);
    mips_add_operation_i(reg_dst, reg_left, reg_right, quad_kind_to_op_type(q->kind));
    temp_reg_add(reg_dst, q->s1->name);

    if (q->s1->type == VT_INT)
        mips_save_reg_to_var_i(reg_dst, q->s1->name);
    else if (q->s1->type == VT_TEMP_INT)
        mips_move_i(temp_reg_get(q->s1->name), reg_dst);
}

static void generate_operation_symbol_i(const char *reg, const symbol *sym)
{
    switch (sym->type)
    {
    case VT_INT:
        mips_load_from_var_i(reg, sym->name);
        break;
    case VT_CONSTANT_INT:
        mips_assign_reg_i(reg, sym->info.var.value.ival);
        break;
    case VT_TEMP_INT:
        mips_move_i(reg, temp_reg_get(sym->name));
        break;
    case VT_CONSTANT_FLOAT:
        mips_assign_reg_i(reg, (int)sym->info.var.value.fval);
        break;
    }
}

static void generate_operation_f(const quad *q)
{
    const char *reg_left = "$f8";
    const char *reg_right = "$f9";

    char reg_dst[16] = {0};
    snprintf(reg_dst, sizeof(reg_dst), "$f%d", next_tmp_float_reg);

    generate_operation_symbol_f(reg_left, q->s2);
    generate_operation_symbol_f(reg_right, q->s3);
    mips_add_operation_f(reg_dst, reg_left, reg_right, quad_kind_to_op_type(q->kind));
    temp_reg_add(reg_dst, q->s1->name);

    if (q->s1->type == VT_FLOAT)
        mips_save_reg_to_var_f(reg_dst, q->s1->name);
    else if (q->s1->type == VT_TEMP_FLOAT)
        mips_move_f(temp_reg_get(q->s1->name), reg_dst);

    next_tmp_float_reg = (next_tmp_float_reg + 1) % 8;
}

static void generate_operation_symbol_f(const char *reg, const symbol *sym)
{
    switch (sym->type)
    {
    case VT_FLOAT:
        mips_load_from_var_f(reg, sym->name);
        break;
    case VT_CONSTANT_FLOAT:
        mips_assign_reg_f(reg, sym->info.var.value.fval);
        break;
    case VT_TEMP_FLOAT:
        mips_move_f(reg, temp_reg_get(sym->name));
        break;
    case VT_CONSTANT_INT:
        mips_assign_reg_f(reg, (float)sym->info.var.value.ival);
        break;
    }
}

static void generate_comparison(const quad *q)
{
    switch (q->s1->type) {
        case VT_INT:
        case VT_TEMP_INT:
            generate_comparison_i(q);
            break;
        case VT_FLOAT:
        case VT_TEMP_FLOAT:
            generate_comparison_f(q);
            break;
    }
}

static void generate_comparison_i(const quad *q)
{
    generate_operation_symbol_i("$a0", q->s1);
    generate_operation_symbol_i("$a1", q->s2);
    mips_add_comparison_i("$a0", "$a1", q->s3->info.label, quad_kind_to_cmp_type(q->kind));
}

static void generate_comparison_f(const quad *q)
{
    generate_operation_symbol_f("$f10", q->s1);
    generate_operation_symbol_f("$f11", q->s2);
    mips_add_comparison_f("$f10", "$f11", q->s3->info.label, quad_kind_to_cmp_type(q->kind));
}

static void generate_save_to_stack(const quad *q)
{
    switch (q->s1->type)
    {
    case VT_INT:
        mips_save_to_stack_i(q->s1->name, q->s2->info.var.value.ival);
        break;
    case VT_FLOAT:
        mips_save_to_stack_f(q->s1->name, q->s2->info.var.value.ival);
        break;
    case VT_CONSTANT_INT:
        mips_save_value_to_stack_i(q->s1->info.var.value.ival, q->s2->info.var.value.ival);
        break;
    case VT_CONSTANT_FLOAT:
        mips_save_value_to_stack_f(q->s1->info.var.value.fval, q->s2->info.var.value.ival);
        break;
    case VT_TEMP_INT:
        mips_save_reg_to_stack_i(temp_reg_get(q->s1->name), q->s2->info.var.value.ival);
        break;
    case VT_TEMP_FLOAT:
        mips_save_reg_to_stack_f(temp_reg_get(q->s1->name), q->s2->info.var.value.ival);
        break;
    }
}

static void generate_restore_var_from_stack(const quad *q)
{
    int a = 5;
    if (q->s1->type == VT_INT)
        mips_restore_var_from_stack_i(q->s1->name, q->s2->info.var.value.ival);
    else if (q->s1->type == VT_FLOAT)
        mips_restore_var_from_stack_f(q->s1->name, q->s2->info.var.value.ival);
    else if (q->s1->type == VT_TEMP_INT)
    {
        char reg_dst[16] = {0};
        snprintf(reg_dst, sizeof(reg_dst), "$t%d", next_tmp_int_reg);
        mips_restore_reg_from_stack_i(reg_dst, q->s2->info.var.value.ival);
        temp_reg_add(reg_dst, q->s1->name);
        next_tmp_int_reg = (next_tmp_int_reg + 1) % 8;
    }
}

/**
 * Génère le code mips permettant de calculer l'offset d'un tableau.
 * Le quad doit être sous la forme (QK_COMPUTE_ADDR_OFFSET, tmp_value, array, index)
 * ATTENTION: index doit avoir été préalablement chargé dans un registre.
 * Ici on sauvegarde le registre dans lequel on stocke l'offset pour pouvoir le réutiliser.
 */
static void generate_compute_addr_offset(const quad *q)
{
    const char *reg_tab = "$t8";
    char reg_dst[16] = {0};
    snprintf(reg_dst, sizeof(reg_dst), "$t%d", next_tmp_int_reg);

    if (q->s2->info.array.known_size)
        mips_load_sym_addr_in_reg(reg_tab, q->s2->name);
    else
        mips_load_sym_word_in_reg(reg_tab, q->s2->name);
    mips_add_operation_i(reg_dst, reg_tab, temp_reg_get(q->s3->name), OP_PLUS);

    temp_reg_add(reg_dst, q->s1->name);
    next_tmp_int_reg = (next_tmp_int_reg + 1) % 8;
}

/**
 * Génère le code mips permettant d'obtenir le contenu d'une adresse et de le stocker dans un registre.
 * Le quad doit être sous la forme (QK_ADDR_GET_VALUE, tmp_value, addr, NULL)
 * ATTENTION : addr doit avoir été préalablement chargé dans un registre.
 * Ici on sauvegarde le registre dans lequel on stocke la valeur pour pouvoir le réutiliser.
 */
static void generate_addr_get_value(const quad *q)
{
    char reg_dst[16] = {0};
    snprintf(reg_dst, sizeof(reg_dst), "$f%d", next_tmp_float_reg);

    mips_load_addr_in_reg_f(temp_reg_get(q->s2->name), reg_dst);

    temp_reg_add(reg_dst, q->s1->name);
    next_tmp_float_reg = (next_tmp_float_reg + 1) % 8;
}

/**
 * Génère le code mips permettant de stocker une valeur dans une adresse.
 * Le quad doit être sous la forme (QK_ADDR_SET_VALUE, tmp_value, addr, NULL)
 * ATTENTION  : tmp_value doit avoir été préalablement chargé dans un registre.
 * ATTENTION2 : addr doit avoir été préalablement chargé dans un registre aussi.
 */
static void generate_addr_set_value(const quad *q)
{
    mips_save_reg_to_addr_f(temp_reg_get(q->s2->name), temp_reg_get(q->s1->name));
}

/**
 * Génère le code mips permettant d'allouer la mémoire pour un tableau.
 * Le quad doit être sous la forme (QK_ALLOC_ARRAY, array, NULL, NULL)
 * ou quad (QK_ALLOC_ARRAY, array, res, NULL)
 */
static void generate_alloc_array(const quad *q) // TODO: Init les valeurs du tableau à 0
{
    if (q->s2 == NULL)
    {
        const char *reg_res = "$a0";
        const char *reg_tmp = "$a1";

        const sym_array *array = &q->s1->info.array;

        // Calcul de la taille totale (4 * dimensions)
        mips_assign_reg_i(reg_res, 4);

        for (int i = 0; i < array->size; i++)
        {
            const symbol *dim = array->dimensions[i];
            // Si la dimension est une variable on a juste besoin de charger cette variable dans un registre
            if (dim->type == VT_INT)
            {
                mips_load_from_var_i(reg_tmp, dim->name);
                mips_add_operation_i(reg_res, reg_res, reg_tmp, OP_MULT);
            }
            else if (dim->type == VT_CONSTANT_INT)
            {
                mips_assign_reg_i(reg_tmp, dim->info.var.value.ival);
                mips_add_operation_i(reg_res, reg_res, reg_tmp, OP_MULT);
            }
        }

        mips_alloc_array(reg_res, q->s1->name);
        generate_init_array_zero(q->s1, reg_res);
    }
    else
    {
        // Ici le type de s1 n'est pas un tableau il y a donc déjà eu tout un calcul de taille du tableau,
        // le résultat devrait se trouver dans le registre associé à q->s2
        mips_alloc_array(temp_reg_get(q->s2->name), q->s1->name);
        generate_init_array_zero(q->s1, temp_reg_get(q->s2->name));
    }
}

/**
 * Permet d'allouer tous les éléments d'un tableau à la valeur 0.
 * @param array le tableau que l'on veut allouer
 * @param size_reg le registre contenant la taille du tableau
 */
static void generate_init_array_zero(const symbol *array, const char *size_reg)
{
    // Ici on sait que la taille du tableau est dans le registre size_reg

    const char* reg_zero = "$f0"; 
    const char* reg_counter = "$v0"; // i
    const char* reg_increment = "$v1"; // 4
    const char* reg_addr = "$t8"; // Adresse du tableau

    mips_assign_reg_f(reg_zero, 0);
    mips_assign_reg_i(reg_counter, 0);
    mips_assign_reg_i(reg_increment, 4);

    if (array->info.array.known_size)
        mips_load_sym_addr_in_reg(reg_addr, array->name);
    else
        mips_load_sym_word_in_reg(reg_addr, array->name);

    char buffer_label[128] = {0};
    snprintf(buffer_label, sizeof(buffer_label), "%s_init_zero", array->name);
    mips_declare_label(buffer_label);
    mips_save_reg_to_addr_f(reg_addr, reg_zero);
    mips_add_operation_i(reg_addr, reg_addr, reg_increment, OP_PLUS);
    mips_add_operation_i(reg_counter, reg_counter, reg_increment, OP_PLUS);
    mips_add_comparison_i(reg_counter, size_reg, buffer_label, CMP_LESS);
}

static void generate_convert_to_float(const quad *q)
{
    // On utilise un registre source fixe pour l'entier
    const char *reg_src = "$t8";
    
    // On charge la valeur entière dans le registre source
    generate_operation_symbol_i(reg_src, q->s2);
    
    // Le registre destination sera un registre flottant
    char reg_dst[16] = {0};
    snprintf(reg_dst, sizeof(reg_dst), "$f%d", next_tmp_float_reg);
    
    // On effectue la conversion
    mips_convert_int_to_float(reg_src, reg_dst);
    
    // On enregistre l'association du registre temporaire
    temp_reg_add(reg_dst, q->s1->name);
    
    // On incrémente l'index du prochain registre flottant
    next_tmp_float_reg = (next_tmp_float_reg + 1) % 8;
}