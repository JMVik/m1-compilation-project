#include "mips.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void write_data_segment(mips_output* output, FILE* file);
void write_text_segment(mips_output* output, FILE* file);
void write_globl_segment(mips_output* output, FILE* file);
void write_main(mips_output* output, FILE* file);

mips_output* mips_create_output() {
    return calloc(1, sizeof(mips_output));
}

void mips_free(mips_output* output) {
    free(output);
}

void mips_add_data(mips_output* output, char* sym, char* type, char* value) {
    //printf("Sym: %s | Type: %s | Value: %s\n", sym, type, value);
    sprintf(output->data.sym[output->data.nb_data], "%s", sym);
    sprintf(output->data.type[output->data.nb_data], "%s", type);
    sprintf(output->data.value[output->data.nb_data], "%s", value);
    output->data.nb_data++;
}

void mips_add_globl(mips_output* output, char* sym) {
    sprintf(output->globl.sym[output->globl.nb_globl], "%s", sym);
}

void mips_write_to_file(mips_output* output, char* filename) {
    sprintf(output->main.instructions[output->main.nb_instructions++], "li $v0, 10");
    sprintf(output->main.instructions[output->main.nb_instructions++], "syscall");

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
    sprintf(output->main.instructions[output->main.nb_instructions++], "la $a0, %s", sym);
    sprintf(output->main.instructions[output->main.nb_instructions++], "li $v0, 4");
    sprintf(output->main.instructions[output->main.nb_instructions++], "syscall");
}

void write_data_segment(mips_output* output, FILE* file) {
    fprintf(file, ".data\n");
    for (int i = 0; i < output->data.nb_data; i++) {
        fprintf(file, "%s: %s %s\n", output->data.sym[i], output->data.type[i], output->data.value[i]);
    }
}

void write_text_segment(mips_output* output, FILE* file) {
    fprintf(file, ".text\n");
    for (int i = 0; i < output->text.nb_text; i++) {
        fprintf(file, "%s:\n", output->text.sym[i]);
    }
}

void write_globl_segment(mips_output* output, FILE* file) {
    fprintf(file, ".globl main\n");
    for (int i = 0; i < output->globl.nb_globl; i++) {
        fprintf(file, "%s\n", output->globl.sym[i]);
    }
}

void write_main(mips_output* output, FILE* file) {
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.nb_instructions; i++) {
        fprintf(file, "    %s\n", output->main.instructions[i]);
    }
}
