#ifndef MIPS_H
#define MIPS_H

#include "symtab.h"

#define MAX_DATA 100
#define MAX_INSTR 1000

typedef struct mips_func {
    int nb;
    char* name;
    char* instr[MAX_INSTR];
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

void mips_add_data(const char* sym, const char* type, const char* value);
void mips_add_globl(const char* sym);
void mips_assign_var_i(const sym* sym_entry, int value);
void mips_assign_var_f(const sym* sym_entry, float value);
void mips_assign_from_reg(const sym* sym_entry, const char* reg);

void mips_add_operation(const char* reg_dest, const char* reg1, const char* reg2, op_type op);
void mips_load_int_into(const char* reg, int value);
void mips_load_float_into(const char* reg, float value);
void mips_load_from_var(const char* reg, const char* value);

void mips_add_function(const char* name);
void mips_set_current_function(const char* name);
void mips_call_function(const char* name);
void mips_add_return(void);

void mips_write_to_file(char* filename);
void mips_print_str(char* sym);
void mips_print_var(const sym* sym_entry);

char* var_type_to_mips_type(var_type type);

#endif // MIPS_H