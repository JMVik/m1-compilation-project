#include "mips.h"
#include "error_logger.h"
#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

mips_output* output = NULL;

bool limit_reached(mips_common common, char* element, int max);

void add_instruction(const char* instr);
void update_data(const char* sym, const char* value);

void write_data_segment(FILE* file);
void write_text_segment(FILE* file);
void write_globl_segment(FILE* file);
void write_main(FILE* file);

//
// Fonctions d'initialisation et de destruction
//
void mips_create_output() {
    output = calloc(1, sizeof(mips_output));
    if (!output) {
        fprintf(stderr, "Failed to create MIPS output.\n");
        exit(EXIT_FAILURE);
    }
}

void mips_free() {
    if (!output) return;
    free(output);
}

//
// Fonctions de vérifications
//
bool limit_reached(mips_common common, char* element, int max){
    if (common.nb >= max) {
        error_logger_add(ERR_SEGMENT_LIMIT_REACHED, element, max);
        return true;
    }
    return false;
}

//
// Fonctions d'ajout/obtention de variables
//
void mips_add_data(const char* sym, const char* type, const char* value) {
    if (limit_reached(output->data.common, "Data", MAX_DATA)) return;
    output->data.sym[output->data.common.nb] = strdup(sym);
    output->data.type[output->data.common.nb] = strdup(type);
    output->data.value[output->data.common.nb] = strdup(value);
    output->data.common.nb++;

    if (limit_reached(output->update_data.common, "Data", MAX_DATA)) return;
    output->update_data.sym[output->update_data.common.nb] = strdup(sym);
    output->update_data.type[output->update_data.common.nb] = strdup(type);
    output->update_data.value[output->update_data.common.nb] = strdup(value);
    output->update_data.common.nb++;
}

void mips_add_globl(char* sym) {
    if (limit_reached(output->globl.common, "Global", MAX_DATA)) return;
    output->globl.sym[output->globl.common.nb++] = strdup(sym);
}

void add_instruction(const char* instr){
    if (limit_reached(output->main.common, "Intruction", MAX_INSTR)) return;
    output->main.instr[output->main.common.nb++] = strdup(instr);
}

char* mips_get_data(const char* sym, bool get_type) {
    for (int i = 0; i < output->update_data.common.nb; i++) {
        if (strcmp(output->update_data.sym[i], sym) == 0) {
            if (get_type) {
                return output->update_data.type[i];
            }
            return output->update_data.value[i];
        }
    }
    error_logger_add(ERR_SYM_NOT_EXIST, sym);
    return NULL;
}

void update_data(const char* sym, const char* value) {
    for (int i = 0; i < output->update_data.common.nb; i++) {
        if (strcmp(output->update_data.sym[i], sym) == 0) {
            free(output->update_data.value[i]);
            output->update_data.value[i] = strdup(value);
            return;
        }
    }
    error_logger_add(ERR_SYM_NOT_EXIST, sym);
}

//
// Fonctions d'affectation des variables
//
// void mips_assign_var_from_var(sym* sym_entry_dest, sym* sym_entry_src) { // DEPRECATED
//     char instr[128] = {0};
//     snprintf(instr, 128, "la $t0, %s", sym_entry_dest->sym);
//     add_instruction(instr);
//     snprintf(instr, 128, "la $t1, %s", sym_entry_src->sym);
//     add_instruction(instr);

//     if (sym_entry_src->type == SINT){
//         add_instruction("lw $t1, 0($t1)");
//         add_instruction("sw $t1, 0($t0)");
//         update_data(sym_entry_dest->sym, sym_entry_src->sym);
//     } else if (sym_entry_src->type == SFLOAT) {
//         add_instruction("l.s $f1, 0($t1)");
//         add_instruction("s.s $f1, 0($t0)");
//         sym_entry_dest->value.fval = sym_entry_src->value.fval;
//     }
// }

void mips_assign_var_i(sym* sym_entry, int value) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    add_instruction(instr);
    snprintf(instr, 128, "li $t1, %d", value);
    add_instruction(instr);
    add_instruction("sw $t1, 0($t0)");
    
    char str_value[32];
    snprintf(str_value, 32, "%d", value);
    update_data(sym_entry->sym, str_value);
}

void mips_assign_var_f(sym* sym_entry, float value) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    add_instruction(instr);

    int int_value;
    memcpy(&int_value, &value, sizeof(float));

    snprintf(instr, 128, "lui $t1, 0x%x", (int_value >> 16) & 0xFFFF);
    add_instruction(instr);
    snprintf(instr, 128, "ori $t1, $t1, 0x%x", int_value & 0xFFFF);
    add_instruction(instr);
    add_instruction("mtc1 $t1, $f1");
    add_instruction("s.s $f1, 0($t0)");

    char str_value[32];
    snprintf(str_value, 32, "%f", value);
    update_data(sym_entry->sym, str_value);
}

//
// Fonctions d'affichage des variables
//
void mips_print_str(char* sym) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $a0, %s", sym);
    add_instruction("li $v0, 4");
    add_instruction(instr);
    add_instruction("syscall");
}

void mips_print_var(sym* sym_entry) {
    char instr[128] = {0};
    snprintf(instr, 128, "la $t0, %s", sym_entry->sym);
    add_instruction(instr);
    if (sym_entry->type == SINT) {
        add_instruction("lw $a0, 0($t0)");
        add_instruction("li $v0, 1");
        add_instruction("syscall");
    } else if (sym_entry->type == SFLOAT) {
        add_instruction("l.s $f12, 0($t0)");
        add_instruction("li $v0, 2");
        add_instruction("syscall");
    }
}

//
// Fonctions d'écriture du fichier MIPS
//
void mips_write_to_file(char* filename) {
    add_instruction("li $v0, 10");
    add_instruction("syscall");

    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        fprintf(stderr, "Error opening file %s\n", filename);
        exit(1);
    }
    write_data_segment(file);
    write_text_segment(file);
    write_globl_segment(file);
    write_main(file);

    fclose(file);
}

void write_data_segment(FILE* file) {
    fprintf(file, ".data\n");
    for (int i = 0; i < output->data.common.nb; i++) {
        fprintf(file, "%s: %s %s\n", output->data.sym[i], output->data.type[i], output->data.value[i]);
    }
}

void write_text_segment(FILE* file) {
    fprintf(file, ".text\n");
    for (int i = 0; i < output->text.common.nb; i++) {
        fprintf(file, "%s\n", output->text.sym[i]);
    }
}

void write_globl_segment(FILE* file) {
    fprintf(file, ".globl main\n");
    for (int i = 0; i < output->globl.common.nb; i++) {
        fprintf(file, "%s\n", output->globl.sym[i]);
    }
}

void write_main(FILE* file) {
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.common.nb; i++) {
        fprintf(file, "    %s\n", output->main.instr[i]);
    }
}