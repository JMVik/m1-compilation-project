#include "mips.h"
#include "error_logger.h"
#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

bool limit_reached(mips_common common, char* element, int max);

void add_instruction(mips_output* output, const char* instr);

void write_data_segment(mips_output* output, FILE* file);
void write_text_segment(mips_output* output, FILE* file);
void write_globl_segment(mips_output* output, FILE* file);
void write_main(mips_output* output, FILE* file);

//
// Fonctions d'initialisation et de destruction
//
mips_output* mips_create_output() {
    return calloc(1, sizeof(mips_output));
}

void mips_free(mips_output* output) {
    free(output);
}

//
// Fonctions de vérifications
//
bool limit_reached(mips_common common, char* element, int max){
    if (common.nb >= max) {
        char err_msg[128] = {0};
        snprintf(err_msg, 128, "%s segment limit exceeded (limit: %d)", element, max);
        error_logger_add(err_msg);
        return true;
    }
    return false;
}

//
// Fonctions d'ajout de variables
//
void mips_add_data(mips_output* output, char* sym, char* type, char* value) {
    if (limit_reached(output->data.common, "Data", MAX_DATA)) return;
    output->data.sym[output->data.common.nb] = strdup(sym);
    output->data.type[output->data.common.nb] = strdup(type);
    output->data.value[output->data.common.nb] = strdup(value);
    output->data.common.nb++;
}

void mips_add_globl(mips_output* output, char* sym) {
    if (limit_reached(output->globl.common, "Global", MAX_DATA)) return;
    output->globl.sym[output->globl.common.nb++] = strdup(sym);
}

void add_instruction(mips_output* output, const char* instr){
    if (limit_reached(output->main.common, "Intruction", MAX_INSTR)) return;
    output->main.instr[output->main.common.nb++] = strdup(instr);
}

//
// Fonctions d'affectation des variables
//
void mips_assign_var_from_var(mips_output* output, sym* sym_entry_dest, sym* sym_entry_src) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry_dest->sym);
    add_instruction(output, instr);

    if (sym_entry_src->type == SINT){
        snprintf(instr, 128, "la $t1, %s", sym_entry_src->sym);
        add_instruction(output, instr);
        add_instruction(output, "lw $t1, 0($t1)");
        add_instruction(output, "sw $t1, 0($t0)");
    }
}

void mips_assign_var_i(mips_output* output, sym* sym_entry, int value) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    add_instruction(output, instr);
    snprintf(instr, 128, "li $t1, %d", value);
    add_instruction(output, instr);
    add_instruction(output, "sw $t1, 0($t0)");
}

void mips_assign_var_f(mips_output* output, sym* sym_entry, float value) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    add_instruction(output, instr);
    snprintf(instr, 128, "li.s $f1, %f", value);
    add_instruction(output, instr);
    add_instruction(output, "s.s $f1, 0($t0)");
}

//
// Fonctions d'affichage des variables
//
void mips_print_str(mips_output* output, char* sym) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $a0, %s", sym);
    add_instruction(output, "li $v0, 4");
    add_instruction(output, instr);
    add_instruction(output, "syscall");
}

void mips_print_var(mips_output* output, sym* sym_entry) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    add_instruction(output, instr);
    if (sym_entry->type == SINT) {
        add_instruction(output, "lw $a0, 0($t0)");
        add_instruction(output, "li $v0, 1");
        add_instruction(output, "syscall");
    } else if (sym_entry->type == SFLOAT) {
        add_instruction(output, "l.s $f12, 0($t0)");
        add_instruction(output, "li $v0, 2");
        add_instruction(output, "syscall");
    }
}

//
// Fonctions d'écriture du fichier MIPS
//
void mips_write_to_file(mips_output* output, char* filename) {
    add_instruction(output, "li $v0, 10");
    add_instruction(output, "syscall");

    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        fprintf(stderr, "Error opening file %s\n", filename);
        exit(1);
    }
    write_data_segment(output, file);
    write_text_segment(output, file);
    write_globl_segment(output, file);
    write_main(output, file);

    fclose(file);
}

void write_data_segment(mips_output* output, FILE* file) {
    fprintf(file, ".data\n");
    for (int i = 0; i < output->data.common.nb; i++) {
        fprintf(file, "%s: %s %s\n", output->data.sym[i], output->data.type[i], output->data.value[i]);
    }
}

void write_text_segment(mips_output* output, FILE* file) {
    fprintf(file, ".text\n");
    for (int i = 0; i < output->text.common.nb; i++) {
        fprintf(file, "%s\n", output->text.sym[i]);
    }
}

void write_globl_segment(mips_output* output, FILE* file) {
    fprintf(file, ".globl main\n");
    for (int i = 0; i < output->globl.common.nb; i++) {
        fprintf(file, "%s\n", output->globl.sym[i]);
    }
}

void write_main(mips_output* output, FILE* file) {
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.common.nb; i++) {
        fprintf(file, "    %s\n", output->main.instr[i]);
    }
}