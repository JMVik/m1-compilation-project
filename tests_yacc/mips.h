#ifndef MIPS_H
#define MIPS_H

#define MAX_DATA 100
#define MAX_INSTRUCTIONS 1000

typedef struct mips_func {
    int nb_instructions;
    char* instructions[MAX_INSTRUCTIONS];
} mips_func;

typedef struct mips_output {
    struct mips_data {
        int nb_data;
        char* sym[MAX_DATA];
        char* type[MAX_DATA];
        char* value[MAX_DATA];
    } mips_data;

    struct mips_text {
        int nb_text;
        char* sym[MAX_DATA];
    } mips_text;

    struct mips_globl {
        int nb_globl;
        char* sym[MAX_DATA];
    } mips_globl;

    mips_func main;
} mips_output;

mips_output* mips_create_output();
void mips_add_data(mips_output* output, char* sym, char* type, char* value);
void mips_add_globl(mips_output* output, char* sym);
void mips_write_to_file(mips_output* output, char* filename);
void mips_print_str(mips_output* output, char* sym);

#endif // MIPS_H