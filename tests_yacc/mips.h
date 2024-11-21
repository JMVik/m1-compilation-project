#ifndef MIPS_H
#define MIPS_H

#include "symtab.h"

#define MAX_DATA 100
#define MAX_INSTR 1000

typedef struct {
    int nb;
} mips_common;

typedef struct mips_func {
    mips_common common;
    char* instr[MAX_INSTR];
} mips_func;

typedef struct mips_data {
    mips_common common;
    char* sym[MAX_DATA];
    char* type[MAX_DATA];
    char* value[MAX_DATA];
} mips_data;

typedef struct mips_text {
    mips_common common;
    char* sym[MAX_DATA];
} mips_text;

typedef struct mips_globl {
    mips_common common;
    char* sym[MAX_DATA];
} mips_globl;

typedef struct mips_output {
    mips_data data;
    mips_text text;
    mips_globl globl;
    mips_func main;
} mips_output;

mips_output* mips_create_output();
void mips_free(mips_output* output);
void mips_add_data(mips_output* output, char* sym, char* type, char* value);
void mips_add_globl(mips_output* output, char* sym);
void mips_write_to_file(mips_output* output, char* filename);
void mips_print_str(mips_output* output, char* sym);
void mips_print_var(mips_output* output, sym* sym_entry);
void mips_assign_var_from_var(mips_output* output, sym* sym_entry_dest, sym* sym_entry_src);
void mips_assign_var_i(mips_output* output, sym* sym_entry, int value);
void mips_assign_var_f(mips_output* output, sym* sym_entry, float value);

#endif // MIPS_H