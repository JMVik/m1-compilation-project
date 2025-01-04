#ifndef MIPS_H
#define MIPS_H

#include <stdbool.h>
#include "symtab.h"

#define MAX_DATA 100
#define MAX_INSTR 1000

typedef struct mips_func {
    int nb;
    char* name;
    char* instr[MAX_INSTR];
    bool has_calls;
} mips_func;

typedef struct mips_functions {
    int nb;
    mips_func functions[MAX_DATA];
} mips_functions;

typedef struct mips_data {
    int nb;
    char* sym[MAX_DATA];
    char* type[MAX_DATA];
    char* value[MAX_DATA];
    char* special[MAX_DATA];
} mips_data;

typedef struct mips_text {
    int nb;
    char* sym[MAX_DATA];
} mips_text;

typedef struct mips_globl {
    int nb;
    char* sym[MAX_DATA];
} mips_globl;

typedef struct mips_output {
    mips_data data;
    mips_text text;
    mips_globl globl;
    mips_functions functions;
    mips_func main;
} mips_output;

extern mips_output* output;
extern mips_func* current_function;

void mips_create_output(void);
void mips_free(void);
void mips_write_to_file(char* filename);

void mips_add_data(const char* sym, const char* type, const char* value);
void mips_add_data_special(const char* sym, const char* type, const char* value, const char* special);
void mips_add_globl(const char* sym);
void mips_assign_reg_i(const char* reg, int value);
void mips_assign_reg_f(const char* reg, float value);
void mips_assign_var_i(const sym* sym_entry, int value);
void mips_assign_var_f(const sym* sym_entry, float value);
void mips_move_i(const char* reg_dest, const char* reg_src);
void mips_move_f(const char* reg_dest, const char* reg_src);
void mips_load_from_var_i(const char* reg, const char* sym);
void mips_load_from_var_f(const char* reg, const char* sym);
void mips_save_reg_to_var_i(const char* reg_src, const char* sym);
void mips_save_reg_to_var_f(const char* reg_src, const char* sym);
void mips_add_operation_i(const char* reg_dest, const char* reg1, const char* reg2, op_type op);
void mips_add_operation_f(const char* reg_dest, const char* reg1, const char* reg2, op_type op);
void mips_add_1_to_reg(const char* reg);
void mips_load_sym_addr_in_reg(const char* reg, const sym* sym_entry);
void mips_convert_int_to_float(const char* int_reg, const char* float_reg);
void mips_convert_float_to_int(const char* float_reg, const char* int_reg);

void mips_save_reg_to_addr_f(const char* reg_addr, const char* reg_value);
void mips_load_addr_in_reg_f(const char* reg_addr, const char* reg_value);

void mips_add_function(const char* name);
void mips_set_current_function(const char* name);
void mips_call_function(const char* name);
void mips_restore_ra(void);
void mips_add_return(void);

void mips_declare_label(const char* label);
void mips_gt_to_label(const char* reg1, const char* reg2, const char* label);
void mips_jump_to_label(const char* label);

void mips_print_str(char* sym);
void mips_print_var(const sym* sym_entry);
void mips_read_var(const sym* entry);
void mips_print_value_from_reg_f(const char* reg);

void mips_alloc_array(const char* symbol, const char* reg_with_size);

void mips_add_comparison_i(const char* reg1, const char* reg2, cmp_type cmp, const char* label);
void mips_add_comparison_f(const char* reg1, const char* reg2, cmp_type cmp, const char* label);

char* var_type_to_mips_type(var_type type);

#endif // MIPS_H