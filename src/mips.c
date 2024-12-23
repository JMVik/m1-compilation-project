#include "mips.h"
#include "error_logger.h"
#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

mips_output* output = NULL;

mips_func* current_function = NULL;

bool limit_reached(mips_common common, char* element, int max);

//void add_instruction(const char* instr); // A remettre en private
void update_data(const char* sym, const char* value);

void write_data_segment(FILE* file);
void write_text_segment(FILE* file);
void write_globl_segment(FILE* file);
void write_functions(FILE* file);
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
    if (!current_function) {
        fprintf(stderr, "No current function set\n"); // TODO: Error handling
        return;
    }

    if (limit_reached(output->globl.common, "Global", MAX_DATA)) return;
    output->globl.sym[output->globl.common.nb++] = strdup(sym);
}

void add_instruction(const char* instr){
    if (limit_reached(current_function->common, "Intruction", MAX_INSTR)) return;
    current_function->instr[current_function->common.nb++] = strdup(instr);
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
// Fonctions de gestion des functions
//
void mips_add_function(const char* name) {
    if (limit_reached(output->functions.common, "Function", MAX_DATA)) return;
    
    int idx = output->functions.common.nb;
    output->functions.functions[idx].name = strdup(name);
    output->functions.functions[idx].common.nb = 0;
    output->functions.common.nb++;
}

void mips_set_current_function(const char* name) {
    if (strcmp(name, "Main") == 0) {
        output->main.name = strdup("Main");
        current_function = &output->main;
        current_function->common.nb = 0;
        fprintf(stderr, "Set current function to Main\n");
        return;
    }
    
    for (int i = 0; i < output->functions.common.nb; i++) {
        if (strcmp(output->functions.functions[i].name, name) == 0) {
            current_function = &output->functions.functions[i];
            current_function->common.nb = 0;
            return;
        }
    }
    current_function = NULL;
}

//
// Fonctions d'écriture du fichier MIPS
//
void mips_write_to_file(char* filename) {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        fprintf(stderr, "Error opening file %s\n", filename); // TODO: Error handling
        exit(1);
    }
    write_data_segment(file);
    write_text_segment(file);
    write_globl_segment(file);
    write_main(file);
    write_functions(file);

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

void write_functions(FILE* file) {
    for (int i = 0; i < output->functions.common.nb; i++) {
        mips_func* func = &output->functions.functions[i];
        fprintf(file, "%s:\n", func->name);
        
        for (int j = 0; j < func->common.nb; j++) {
            fprintf(file, "    %s\n", func->instr[j]);
        }
    }
    fprintf(file, "    jr $ra\n");
}

void write_main(FILE* file) {
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.common.nb; i++) {
        fprintf(file, "    %s\n", output->main.instr[i]);
    }
    fprintf(file, "    li $v0, 10\n");
    fprintf(file, "    syscall\n");
}