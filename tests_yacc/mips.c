#include "mips.h"
#include "error_logger.h"
#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void check_data_limit(mips_data data);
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
void check_data_limit(mips_data data){
    if (data.nb_data >= MAX_DATA) {
        char err_msg[128] = {0};
        snprintf(err_msg, 128, "Data segment limit exceeded (limit: %d)", MAX_DATA);
        error_logger_add(err_msg);
    }
}

//
// Fonctions d'ajout de variables
//
void mips_add_data(mips_output* output, char* sym, char* type, char* value) {
    check_data_limit(output->data);
    output->data.sym[output->data.nb_data] = strdup(sym);
    output->data.type[output->data.nb_data] = strdup(type);
    output->data.value[output->data.nb_data] = strdup(value);
    output->data.nb_data++;
}

void mips_add_globl(mips_output* output, char* sym) {
    output->globl.sym[output->globl.nb_globl] = strdup(sym);
    output->globl.nb_globl++;
}

//
// Fonctions d'affectation des variables
//
void mips_assign_var_from_var(mips_output* output, sym* sym_entry_dest, sym* sym_entry_src) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry_dest->sym);
    output->main.instr[output->main.nb_instr++] = strdup(instr);

    if (sym_entry_src->type == SINT){
        snprintf(instr, 128, "la $t1, %s", sym_entry_src->sym);
        output->main.instr[output->main.nb_instr++] = strdup(instr);
        output->main.instr[output->main.nb_instr++] = "lw $t1, 0($t1)";
        output->main.instr[output->main.nb_instr++] = "sw $t1, 0($t0)";
    }
}

void mips_assign_var_i(mips_output* output, sym* sym_entry, int value) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    output->main.instr[output->main.nb_instr++] = strdup(instr);
    snprintf(instr, 128, "li $t1, %d", value);
    output->main.instr[output->main.nb_instr++] = strdup(instr);
    output->main.instr[output->main.nb_instr++] = "sw $t1, 0($t0)";
}

void mips_assign_var_f(mips_output* output, sym* sym_entry, float value) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    output->main.instr[output->main.nb_instr++] = strdup(instr);
    snprintf(instr, 128, "li.s $f1, %f", value);
    output->main.instr[output->main.nb_instr++] = strdup(instr);
    output->main.instr[output->main.nb_instr++] = "s.s $f1, 0($t0)";
}

//
// Fonctions d'affichage des variables
//
void mips_print_str(mips_output* output, char* sym) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $a0, %s", sym);
    output->main.instr[output->main.nb_instr++] = "li $v0, 4";
    output->main.instr[output->main.nb_instr++] = strdup(instr);
    output->main.instr[output->main.nb_instr++] = "syscall";
}

void mips_print_var(mips_output* output, sym* sym_entry) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    output->main.instr[output->main.nb_instr++] = strdup(instr);
    if (sym_entry->type == SINT) {
        output->main.instr[output->main.nb_instr++] = "lw $a0, 0($t0)";
        output->main.instr[output->main.nb_instr++] = "li $v0, 1";
        output->main.instr[output->main.nb_instr++] = "syscall";
    } else if (sym_entry->type == SFLOAT) {
        output->main.instr[output->main.nb_instr++] = "l.s $f12, 0($t0)";
        output->main.instr[output->main.nb_instr++] = "li $v0, 2";
        output->main.instr[output->main.nb_instr++] = "syscall";
    }
}

//
// Fonctions d'écriture du fichier MIPS
//
void mips_write_to_file(mips_output* output, char* filename) {
    output->main.instr[output->main.nb_instr++] = "li $v0, 10";
    output->main.instr[output->main.nb_instr++] = "syscall";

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

void write_data_segment(mips_output* output, FILE* file) {
    fprintf(file, ".data\n");
    for (int i = 0; i < output->data.nb_data; i++) {
        fprintf(file, "%s: %s %s\n", output->data.sym[i], output->data.type[i], output->data.value[i]);
    }
}

void write_text_segment(mips_output* output, FILE* file) {
    fprintf(file, ".text\n");
    for (int i = 0; i < output->text.nb_text; i++) {
        fprintf(file, "%s\n", output->text.sym[i]);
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
    for (int i = 0; i < output->main.nb_instr; i++) {
        fprintf(file, "    %s\n", output->main.instr[i]);
    }
}