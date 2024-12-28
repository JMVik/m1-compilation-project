#include "mips.h"
#include "error_logger.h"
#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

mips_output* output = NULL;

mips_func* current_function = NULL;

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
bool limit_reached(int nb, char* element, int max) {
    if (nb >= max) {
        error_logger_add(ERR_SEGMENT_LIMIT_REACHED, element, max);
        return true;
    }
    return false;
}

//
// Fonctions d'ajout/obtention de variables
//
void mips_add_data(const char* sym, const char* type, const char* value) {
    if (limit_reached(output->data.nb, "Data", MAX_DATA)) return;
    output->data.sym[output->data.nb] = strdup(sym);
    output->data.type[output->data.nb] = strdup(type);
    output->data.value[output->data.nb] = strdup(value);
    output->data.nb++;

    if (limit_reached(output->update_data.nb, "Data", MAX_DATA)) return;
    output->update_data.sym[output->update_data.nb] = strdup(sym);
    output->update_data.type[output->update_data.nb] = strdup(type);
    output->update_data.value[output->update_data.nb] = strdup(value);
    output->update_data.nb++;
}

void mips_add_globl(char* sym) {
    if (!current_function) {
        fprintf(stderr, "No current function set\n"); // TODO: Error handling
        return;
    }

    if (limit_reached(output->globl.nb, "Global", MAX_DATA)) return;
    output->globl.sym[output->globl.nb++] = strdup(sym);
}

void add_instruction(const char* instr) {
    if (limit_reached(current_function->nb, "Intruction", MAX_INSTR)) return;
    current_function->instr[current_function->nb++] = strdup(instr);
}

char* mips_get_data(const char* sym, bool get_type) {
    for (int i = 0; i < output->update_data.nb; i++) {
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
    for (int i = 0; i < output->update_data.nb; i++) {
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
    snprintf(instr, sizeof(instr), "la $t0, %s", sym_entry->sym);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "li $t1, %d", value);
    add_instruction(instr);
    add_instruction("sw $t1, 0($t0)");
}

void mips_assign_var_f(sym* sym_entry, float value) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "la $t0, %s", sym_entry->sym);
    add_instruction(instr);

    int int_value;
    memcpy(&int_value, &value, sizeof(float));

    snprintf(instr, sizeof(instr), "lui $t1, 0x%x", (int_value >> 16) & 0xFFFF);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "ori $t1, $t1, 0x%x", int_value & 0xFFFF);
    add_instruction(instr);
    add_instruction("mtc1 $t1, $f1");
    add_instruction("s.s $f1, 0($t0)");
}

void mips_assign_from_reg(const sym* sym_entry, const char* reg) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "sw %s %s", reg, sym_entry->sym);
    add_instruction(instr);
}

void mips_add_operation(const char* reg_dest, const char* reg1, const char* reg2, const op_type op) {
    char instr[128] = {0};
    switch (op) {
    case OP_MULT:
        snprintf(instr, sizeof(instr), "mul %s, %s, %s", reg_dest, reg1, reg2);
        break;
    case OP_DIV:
        snprintf(instr, sizeof(instr), "div %s, %s, %s", reg_dest, reg1, reg2);
        break;
    case OP_MINUS:
        snprintf(instr, sizeof(instr), "sub %s, %s, %s", reg_dest, reg1, reg2);
        break;
    case OP_PLUS:
        snprintf(instr, sizeof(instr), "add %s, %s, %s", reg_dest, reg1, reg2);
        break;
    }
    add_instruction(instr);
}

void mips_load_int_into(const char* reg, const int value) {
    char buffer[128] = {0};
    snprintf(buffer, sizeof(buffer), "li %s, %d", reg, value);
    add_instruction(buffer);
}

void mips_load_float_into(const char* reg, const float value) {
    char buffer[128] = {0};
    snprintf(buffer, sizeof(buffer), "li %s, %.3f", reg, value);
    add_instruction(buffer);
}

void mips_load_from_var(const char* reg, const char* value) {
    char buffer[128] = {0};
    snprintf(buffer, sizeof(buffer), "lw %s, %s", reg, value);
    add_instruction(buffer);
}

void mips_move(const char *reg_dest, const char *reg_src) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "move %s, %s", reg_dest, reg_src);
    add_instruction(instr);
}

//
// Fonctions d'affichage des variables
//
void mips_print_str(char* sym) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "la $a0, %s", sym);
    add_instruction("li $v0, 4");
    add_instruction(instr);
    add_instruction("syscall");
}

void mips_print_var(sym* sym_entry) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "la $t0, %s", sym_entry->sym);
    add_instruction(instr);
    if (sym_entry->type == VT_INT) {
        add_instruction("lw $a0, 0($t0)");
        add_instruction("li $v0, 1");
        add_instruction("syscall");
    } else if (sym_entry->type == VT_FLOAT) {
        add_instruction("l.s $f12, 0($t0)");
        add_instruction("li $v0, 2");
        add_instruction("syscall");
    }
}

char *var_type_to_mips_type(var_type type) {
    switch (type) {
        case VT_INT:
            return ".word";
        case VT_FLOAT:
            return ".float";
        default:
            error_logger_add(ERR_SYM_TYPE_NOT_EXIST, var_type_to_string(type), "MIPS");
            return NULL;
    }
}

//
// Fonctions de gestion des functions
//
void mips_add_function(const char* name) {
    if (limit_reached(output->functions.nb, "Function", MAX_DATA)) return;
    
    int idx = output->functions.nb;
    output->functions.functions[idx].name = strdup(name);
    output->functions.functions[idx].nb = 0;
    output->functions.nb++;
}

void mips_set_current_function(const char* name) {
    if (strcmp(name, "Main") == 0) {
        output->main.name = strdup("Main");
        current_function = &output->main;
        current_function->nb = 0;
        return;
    }
    
    for (int i = 0; i < output->functions.nb; i++) {
        if (strcmp(output->functions.functions[i].name, name) == 0) {
            current_function = &output->functions.functions[i];
            current_function->nb = 0;
            return;
        }
    }
    current_function = NULL;
}

void mips_call_function(const char *name) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "jal %s", name);
    add_instruction(instr);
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
    for (int i = 0; i < output->data.nb; i++) {
        fprintf(file, "%s: %s %s\n", output->data.sym[i], output->data.type[i], output->data.value[i]);
    }
}

void write_text_segment(FILE* file) {
    fprintf(file, ".text\n");
    for (int i = 0; i < output->text.nb; i++) {
        fprintf(file, "%s\n", output->text.sym[i]);
    }
}

void write_globl_segment(FILE* file) {
    fprintf(file, ".globl main\n");
    for (int i = 0; i < output->globl.nb; i++) {
        fprintf(file, "%s\n", output->globl.sym[i]);
    }
}

void write_functions(FILE* file) {
    for (int i = 0; i < output->functions.nb; i++) {
        mips_func* func = &output->functions.functions[i];
        fprintf(file, "%s:\n", func->name);
        
        for (int j = 0; j < func->nb; j++) {
            fprintf(file, "    %s\n", func->instr[j]);
        }
    }
}

void write_main(FILE* file) {
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.nb; i++) {
        fprintf(file, "    %s\n", output->main.instr[i]);
    }
    fprintf(file, "    li $v0, 10\n");
    fprintf(file, "    syscall\n");
}