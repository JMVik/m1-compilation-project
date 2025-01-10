#ifndef MIPS_H
#define MIPS_H

#include "symtab.h"

typedef struct mips_func
{
    int size;
    int capacity;
    char *name;
    char **instr;
} mips_func;

typedef struct mips_data
{
    int size;
    int capacity;
    char **symbols;
    char **types;
    char **values;
    char **specials;
} mips_data;

typedef struct mips_text
{
    int size;
    int capacity;
    char **symbols;
} mips_text;

typedef struct mips_globl
{
    int size;
    int capacity;
    char **symbols;
} mips_globl;

typedef struct mips_functions
{
    int size;
    int capacity;
    mips_func *functions;
} mips_functions;

typedef struct mips_output
{
    mips_data data;
    mips_text text;
    mips_globl globl;
    mips_func main;
    mips_functions functions;
} mips_output;

extern mips_output *output;

void mips_create_output(void);
void mips_free(void);
void mips_write_to_file(const char *filename);

void mips_add_data(const char *symbol, const char *type, const char *value);
void mips_add_data_special(const char *symbol, const char *type, const char *value, const char *special);

void mips_assign_reg_i(const char *reg, int value);
void mips_assign_reg_f(const char *reg, float value);
void mips_load_from_var_i(const char *reg, const char *symbol);
void mips_load_from_var_f(const char *reg, const char *symbol);
void mips_load_sym_addr_in_reg(const char *reg, const char *symbol);
void mips_load_sym_word_in_reg(const char *reg, const char *symbol);
void mips_load_addr_in_reg_f(const char *reg_addr, const char *reg_value);
void mips_save_reg_to_addr_f(const char *reg_addr, const char *reg_value);
void mips_save_reg_to_var_i(const char *reg, const char *symbol);
void mips_save_reg_to_var_f(const char *reg, const char *symbol);
void mips_move_i(const char *reg_dest, const char *reg_src);
void mips_move_f(const char *reg_dest, const char *reg_src);
void mips_add_operation_i(const char *reg_dest, const char *reg1, const char *reg2, op_type op);
void mips_add_operation_f(const char *reg_dest, const char *reg1, const char *reg2, op_type op);
void mips_add_comparison_i(const char *reg1, const char *reg2, const char *label, cmp_type cmp);
void mips_add_comparison_f(const char *reg1, const char *reg2, const char *label, cmp_type cmp);
void mips_convert_int_to_float(const char *reg_int, const char *reg_float);
void mips_convert_float_to_int(const char *reg_float, const char *reg_int);

void mips_add_function(const char *name);
void mips_set_current_function(const char *name);
void mips_call_function(const char *name);
void mips_declare_label(const char *label);
void mips_jump_to_label(const char *label);
void mips_add_return(void);
void mips_alloc_array(const char *reg_with_size, const char *symbol);

void mips_reserve_stack(int bytes);
void mips_restore_stack(int bytes);
void mips_save_ra(void);
void mips_restore_ra(void);
void mips_save_to_stack_i(const char *name, int offset);
void mips_save_to_stack_f(const char *name, int offset);
void mips_save_value_to_stack_i(int value, int offset);
void mips_save_value_to_stack_f(float value, int offset);
void mips_save_reg_to_stack_i(const char *reg, int offset);
void mips_save_reg_to_stack_f(const char *reg, int offset);
void mips_restore_var_from_stack_i(const char *name, int offset);
void mips_restore_var_from_stack_f(const char *name, int offset);
void mips_restore_reg_from_stack_i(const char *reg, int offset);

void mips_print_str(const char *symbol, bool newline);
void mips_print_newline(void);
void mips_print_space(void);
void mips_print_id_i(const char *symbol);
void mips_print_id_f(const char *symbol);
void mips_read_var_i(const char *symbol);
void mips_read_var_f(const char *symbol);
void mips_print_reg_f(const char *reg, bool newline);

#endif // MIPS_H