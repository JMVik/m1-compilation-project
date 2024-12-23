#ifndef MIPS_H
#define MIPS_H

#include <stdbool.h>
#include "symtab.h"

#define MAX_DATA 100
#define MAX_INSTR 1000

typedef struct {
    int nb;
} mips_common;

typedef struct mips_func {
    mips_common common;
    char* name;
    char* instr[MAX_INSTR];
} mips_func;

typedef struct mips_functions {
    mips_common common;
    mips_func functions[MAX_DATA];
} mips_functions;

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
    mips_data update_data;
    mips_text text;
    mips_globl globl;
    mips_functions functions;
    mips_func main;
} mips_output;

extern mips_output* output;
extern mips_func* current_function;

void mips_create_output();
void mips_free();

void mips_add_data(const char* sym, const char* type, const char* value);
void mips_add_globl(char* sym);
char* mips_get_data(const char* sym, bool get_type);
void mips_assign_var_i(sym* sym_entry, int value);
void mips_assign_var_f(sym* sym_entry, float value);
void add_instruction(const char* instr); // A remettre en private

void mips_add_function(const char* name);
void mips_set_current_function(const char* name);

void mips_write_to_file(char* filename);
void mips_print_str(char* sym);
void mips_print_var(sym* sym_entry);

#endif // MIPS_H