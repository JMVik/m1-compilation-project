#include "mips.h"
#include "error_logger.h"
#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

mips_output* output = NULL;

mips_func* current_function = NULL;

void __add_instruction(const char* instr); // A remettre en private
void __write_data_segment(FILE* file);
void __write_text_segment(FILE* file);
void __write_globl_segment(FILE* file);
void __write_functions(FILE* file);
void __write_main(FILE* file);

/**
 * Create the MIPS output structure if it fails to allocate memory, the program will exit.
 */
void mips_create_output(void) {
    output = calloc(1, sizeof(mips_output));
    if (output == NULL) {
        fprintf(stderr, "Failed to create MIPS output.\n");
        exit(EXIT_FAILURE);
    }
}

/**
 * Free the MIPS output structure.
 */
void mips_free(void) {
    if (output == NULL) return;
    free(output);
}

/**
 * Check if the number of elements is greater than the maximum allowed.
 * If it is, log an error and return true.
 * 
 * @param nb The number of elements
 * @param element The name of the element
 * @param max The maximum number of elements allowed
 * @return true if the limit is reached, false otherwise
 */
bool limit_reached(int nb, char* element, int max) {
    if (nb >= max) {
        error_logger_add(ERR_SEGMENT_LIMIT_REACHED, element, max);
        return true;
    }
    return false;
}

/**
 * Add data to the data segment.
 * 
 * WARNING: This function will add the data to the update_data segment too.
 * @param sym The symbol of the data
 * @param type The type of the data
 * @param value The value of the data
 */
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

/**
 * Add a symbol to the .globl segment.
 * 
 * @param sym The symbol to add
 */
void mips_add_globl(char* sym) {
    if (!current_function) {
        fprintf(stderr, "No current function set\n"); // TODO: Error handling
        return;
    }

    if (limit_reached(output->globl.nb, "Global", MAX_DATA)) return;
    output->globl.sym[output->globl.nb++] = strdup(sym);
}

/**
 * Assign a integer value to a variable in the symbol table.
 * 
 * @param sym_entry The symbol table entry to assign the value to
 * @param value The value to assign
 */
void mips_assign_var_i(sym* sym_entry, int value) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "la $t0, %s", sym_entry->sym);
    __add_instruction(instr);
    snprintf(instr, sizeof(instr), "li $t1, %d", value);
    __add_instruction(instr);
    __add_instruction("sw $t1, 0($t0)");
}

/**
 * Assign a float value to a variable in the symbol table.
 * 
 * @param sym_entry The symbol table entry to assign the value to
 * @param value The value to assign
 */
void mips_assign_var_f(sym* sym_entry, float value) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "la $t0, %s", sym_entry->sym);
    __add_instruction(instr);

    int int_value;
    memcpy(&int_value, &value, sizeof(float));

    snprintf(instr, sizeof(instr), "lui $t1, 0x%x", (int_value >> 16) & 0xFFFF);
    __add_instruction(instr);
    snprintf(instr, sizeof(instr), "ori $t1, $t1, 0x%x", int_value & 0xFFFF);
    __add_instruction(instr);
    __add_instruction("mtc1 $t1, $f1");
    __add_instruction("s.s $f1, 0($t0)");
}

/**
 * Assign the value of a register to a variable in the symbol table.
 * 
 * @param sym_entry The symbol table entry to assign the value to
 * @param reg The register to assign the value from
 */
void mips_assign_from_reg(const sym* sym_entry, const char* reg) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "sw %s %s", reg, sym_entry->sym);
    __add_instruction(instr);
}

/**
 * Add an operation to the current function i.e. add, m
 * 
 * @param reg_dest The destination register
 * @param reg1 The first register
 * @param reg2 The second register
 * @param op The operation to perform
 */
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
    __add_instruction(instr);
}

/**
 * Load an integer value into a register.
 * 
 * @param reg The register to load the value into
 * @param value The value to load
 */
void mips_load_int_into(const char* reg, const int value) {
    char buffer[128] = {0};
    snprintf(buffer, sizeof(buffer), "li %s, %d", reg, value);
    __add_instruction(buffer);
}

/**
 * Load a float value into a register.
 * 
 * @param reg The register to load the value into
 * @param value The value to load
 */
void mips_load_float_into(const char* reg, const float value) {
    char buffer[128] = {0};
    snprintf(buffer, sizeof(buffer), "li %s, %.3f", reg, value);
    __add_instruction(buffer);
}


/**
 * Load a value from a variable into a register.
 * 
 * @param reg The register to load the value into
 * @param value The value to load
 */
void mips_load_from_var(const char* reg, const char* value) {
    char buffer[128] = {0};
    snprintf(buffer, sizeof(buffer), "lw %s, %s", reg, value);
    __add_instruction(buffer);
}


/**
 * Print a string which is in the data segment.
 * 
 * @param sym The symbol of the string
 */
void mips_print_str(char* sym) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "la $a0, %s", sym);
    __add_instruction("li $v0, 4");
    __add_instruction(instr);
    __add_instruction("syscall");
}

/**
 * Print a variable which is in the data segment.
 * 
 * @param sym_entry The symbol table entry of the variable
 */
void mips_print_var(sym* sym_entry) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "la $t0, %s", sym_entry->sym);
    __add_instruction(instr);
    if (sym_entry->type == VT_INT) {
        __add_instruction("lw $a0, 0($t0)");
        __add_instruction("li $v0, 1");
        __add_instruction("syscall");
    } else if (sym_entry->type == VT_FLOAT) {
        __add_instruction("l.s $f12, 0($t0)");
        __add_instruction("li $v0, 2");
        __add_instruction("syscall");
    }
}

/**
 * Convert a variable type to a MIPS type.
 * 
 * @param type The variable type to convert
 * @return The MIPS type
 */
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

/**
 * Add a function to the output.
 * 
 * @param name The name of the function
 */
void mips_add_function(const char* name) {
    if (limit_reached(output->functions.nb, "Function", MAX_DATA)) return;
    
    int idx = output->functions.nb;
    output->functions.functions[idx].name = strdup(name);
    output->functions.functions[idx].nb = 0;
    output->functions.nb++;
}

/**
 * Set the current function to the one with the given name.
 * 
 * @param name The name of the function
 */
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

/**
 * Call a function.
 * 
 * @param name The name of the function to call
 */
void mips_call_function(const char *name) {
    char instr[128] = {0};
    snprintf(instr, sizeof(instr), "jal %s", name);
    __add_instruction(instr);
}

/**
 * Add a return instruction to the current function.
 */
void mips_add_return() {
    __add_instruction("jr $ra");
}

/**
 * Write the MIPS output to a file.
 * 
 * @param filename The name of the file to write to
 */
void mips_write_to_file(char* filename) {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        fprintf(stderr, "Error opening file %s\n", filename); // TODO: Error handling
        exit(1);
    }
    __write_data_segment(file);
    __write_text_segment(file);
    __write_globl_segment(file);
    __write_main(file);
    __write_functions(file);

    fclose(file);
}

void __add_instruction(const char* instr) {
    if (limit_reached(current_function->nb, "Intruction", MAX_INSTR)) return;
    current_function->instr[current_function->nb++] = strdup(instr);
}

void __write_data_segment(FILE* file) {
    fprintf(file, ".data\n");
    for (int i = 0; i < output->data.nb; i++) {
        fprintf(file, "%s: %s %s\n", output->data.sym[i], output->data.type[i], output->data.value[i]);
    }
}

void __write_text_segment(FILE* file) {
    fprintf(file, ".text\n");
    for (int i = 0; i < output->text.nb; i++) {
        fprintf(file, "%s\n", output->text.sym[i]);
    }
}

void __write_globl_segment(FILE* file) {
    fprintf(file, ".globl main\n");
    for (int i = 0; i < output->globl.nb; i++) {
        fprintf(file, "%s\n", output->globl.sym[i]);
    }
}

void __write_functions(FILE* file) {
    for (int i = 0; i < output->functions.nb; i++) {
        mips_func* func = &output->functions.functions[i];
        fprintf(file, "%s:\n", func->name);
        
        for (int j = 0; j < func->nb; j++) {
            fprintf(file, "    %s\n", func->instr[j]);
        }
    }
}

void __write_main(FILE* file) {
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.nb; i++) {
        fprintf(file, "    %s\n", output->main.instr[i]);
    }
    fprintf(file, "    li $v0, 10\n");
    fprintf(file, "    syscall\n");
}