#ifndef MIPS_H
#define MIPS_H

#define MAX_DATA 100
#define MAX_INSTRUCTIONS 1000
#define SIZE_INSTRUCTION 256

typedef struct mips_func {
    int nb_instructions;
    char instructions[MAX_INSTRUCTIONS][SIZE_INSTRUCTION];
} mips_func;

typedef struct mips_data {
    int nb_data;
    char sym[MAX_DATA][SIZE_INSTRUCTION];
    char type[MAX_DATA][SIZE_INSTRUCTION];
    char value[MAX_DATA][SIZE_INSTRUCTION];
} mips_data;

typedef struct mips_text {
    int nb_text;
    char sym[MAX_DATA][SIZE_INSTRUCTION];
} mips_text;

typedef struct mips_globl {
    int nb_globl;
    char sym[MAX_DATA][SIZE_INSTRUCTION];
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

#endif // MIPS_H