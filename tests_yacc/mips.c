#include "mips.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void write_data_segment(mips_output* output, FILE* file);
void write_text_segment(mips_output* output, FILE* file);
void write_globl_segment(mips_output* output, FILE* file);
void write_main(mips_output* output, FILE* file);

mips_output* mips_create_output() {
    mips_output* output = malloc(sizeof(output));
    output->mips_data.nb_data = 0;
    output->mips_text.nb_text = 0;
    output->mips_globl.nb_globl = 0;
    output->main = (mips_func) { .nb_instructions = 0 };
    return output;
}

void mips_add_data(mips_output* output, char* sym, char* type, char* value) {
    output->mips_data.sym[output->mips_data.nb_data] = strdup(sym);
    output->mips_data.type[output->mips_data.nb_data] = strdup(type);
    output->mips_data.value[output->mips_data.nb_data++] = strdup(value);
}

void mips_add_globl(mips_output* output, char* sym) {
    output->mips_globl.sym[output->mips_globl.nb_globl++] = strdup(sym);
}

void mips_write_to_file(mips_output* output, char* filename) {
    output->main.instructions[output->main.nb_instructions++] = "li $v0, 10";
    output->main.instructions[output->main.nb_instructions++] = "syscall";

    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        fprintf(stderr, "Error opening file %s\n", filename);
        exit(1);
    }
    write_data_segment(output, file);
    write_text_segment(output, file);
    write_globl_segment(output, file);
    write_main(output, file);
}

void mips_print_str(mips_output* output, char* sym) {
    char instruction[256];
    sprintf(instruction, "la $a0, %s", sym);
    output->main.instructions[output->main.nb_instructions++] = strdup(instruction);
    output->main.instructions[output->main.nb_instructions++] = "li $v0, 4";
    output->main.instructions[output->main.nb_instructions++] = "syscall";
}

void write_data_segment(mips_output* output, FILE* file) {
    fprintf(file, ".data\n");
    for (int i = 0; i < output->mips_data.nb_data; i++) {
        fprintf(file, "%s: %s %s\n", output->mips_data.sym[i], output->mips_data.type[i], output->mips_data.value[i]);
    }
}

void write_text_segment(mips_output* output, FILE* file) {
    fprintf(file, ".text\n");
    for (int i = 0; i < output->mips_text.nb_text; i++) {
        fprintf(file, "%s:\n", output->mips_text.sym[i]);
    }
}

void write_globl_segment(mips_output* output, FILE* file) {
    fprintf(file, ".globl main\n");
    for (int i = 0; i < output->mips_globl.nb_globl; i++) {
        fprintf(file, "%s\n", output->mips_globl.sym[i]);
    }
}

void write_main(mips_output* output, FILE* file) {
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.nb_instructions; i++) {
        fprintf(file, "    %s\n", output->main.instructions[i]);
    }
}
