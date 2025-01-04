#include "mips.h"
#include "error_logger.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#define INSTR_SIZE 128

mips_output* output = NULL;

mips_func* current_function = NULL;

static bool limit_reached(int nb, char* element, int max);
static void add_instruction(const char* instr);
static void add_syscall(void);
static void mips_print_newline(void);
static void write_data_segment(FILE* file);
static void write_text_segment(FILE* file);
static void write_globl_segment(FILE* file);
static void write_functions(FILE* file);
static void write_main(FILE* file);

/**
 * Create the MIPS output structure if it fails to allocate memory, the program will exit.
 */
void mips_create_output(void) {
    output = calloc(1, sizeof(mips_output));
    if (output == NULL) {
        fprintf(stderr, "Failed to create MIPS output.\n");
        exit(EXIT_FAILURE);
    }

    mips_add_data("newline", ".asciiz", "\"\\n\"");
}

/**
 * Free the MIPS output structure.
 */
void mips_free(void) {
    if (output == NULL) return;
    free(output);
}

/**
 * Write the MIPS output to a file, it will write all the segments in the following order:
 * Data, Text, Global, Main, Functions. If it fails to open the file, the program will exit.
 * 
 * @param filename The name of the file to write to.
 */
void mips_write_to_file(char* filename) {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        fprintf(stderr, "Error opening file %s\n", filename);
        exit(1);
    }
    write_data_segment(file);
    write_text_segment(file);
    write_globl_segment(file);
    write_main(file);
    write_functions(file);
    fclose(file);
}

/**
 * Add data to the data segment. A data is composed of a symbol, a type and a value.
 *
 * WARNING: This function will strdup all of its parameters.
 * @param sym The symbol of the data
 * @param type The type of the data
 * @param value The value of the data
 */
void mips_add_data(const char* sym, const char* type, const char* value) {
    if (limit_reached(output->data.nb, "Data", MAX_DATA)) return;
    output->data.sym[output->data.nb] = strdup(sym);
    output->data.type[output->data.nb] = strdup(type);
    output->data.value[output->data.nb] = strdup(value);
    output->data.special[output->data.nb] = NULL;
    output->data.nb++;
}

/**
 * Add data to the data segment. A data is composed of a symbol, a type and a value.
 *
 * WARNING: This function will strdup all of its parameters.
 * @param sym The symbol of the data
 * @param type The type of the data
 * @param value The value of the data
 * @param special The special value of the data for example ".align 2"
 */
void mips_add_data_special(const char* sym, const char* type, const char* value, const char* special) {
    if (limit_reached(output->data.nb, "Data", MAX_DATA)) return;
    output->data.sym[output->data.nb] = strdup(sym);
    output->data.type[output->data.nb] = strdup(type);
    output->data.value[output->data.nb] = strdup(value);
    output->data.special[output->data.nb] = strdup(special);
    output->data.nb++;
}

/**
 * Add a symbol to the global segment.
 *
 * WARNING: this function will strdup its parameter.
 * @param sym The symbol to add
 */
void mips_add_globl(const char* sym) {
    if (current_function == NULL) {
        error_logger_add(ERR_NO_CURRENT_FUNCTION);
        return;
    }
    if (limit_reached(output->globl.nb, "Global", MAX_DATA)) return;
    output->globl.sym[output->globl.nb++] = strdup(sym);
}

/**
 * Assign a INTEGER value to a register.
 *
 * @param reg The register to assign the value to.
 * @param value The INTEGER value to assign.
 */
void mips_assign_reg_i(const char* reg, const int value) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "li %s, %d", reg, value);
    add_instruction(instr);
}

/**
 * Assign a FLOAT value to a register.
 *
 * @param reg The register to assign the value to.
 * @param value The FLOAT value to assign.
 */
void mips_assign_reg_f(const char* reg, const float value) {
    char instr[INSTR_SIZE] = {0};

    int int_value;
    memcpy(&int_value, &value, sizeof(float));
    snprintf(instr, sizeof(instr), "lui $t1, 0x%x", (int_value >> 16) & 0xFFFF);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "ori $t1, $t1, 0x%x", int_value & 0xFFFF);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "mtc1 $t1, %s", reg);
    add_instruction(instr);
}

/**
 * Assign a INTEGER value to a variable.
 *
 * @param sym_entry The symbol entry to assign the value to.
 * @param value The INTEGER value to assign.
 */
void mips_assign_var_i(const sym* sym_entry, const int value) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "li $a0, %d", value);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "sw $a0, %s", sym_entry->sym);
    add_instruction(instr);
}

/**
 * Assign a FLOAT value to a variable.
 *
 * @param sym_entry The symbol entry to assign the value to.
 * @param value The FLOAT value to assign.
 */
void mips_assign_var_f(const sym* sym_entry, const float value) {
    char instr[INSTR_SIZE] = {0};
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

/**
 * Move the INTEGER value of a register to another register.
 *
 * @param reg_dest The destination register.
 * @param reg_src The source register.
 */
void mips_move_i(const char* reg_dest, const char* reg_src) {
    if (strcmp(reg_dest, reg_src) == 0) return;
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "move %s %s", reg_dest, reg_src);
    add_instruction(instr);
}

/**
 * Move the FLOAT value of a register to another register.
 *
 * @param reg_dest The destination register.
 * @param reg_src The source register.
 */
void mips_move_f(const char* reg_dest, const char* reg_src) {
    if (strcmp(reg_dest, reg_src) == 0) return;
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "mov.s %s %s", reg_dest, reg_src);
    add_instruction(instr);
}

/**
 * Load the INTEGER value of a variable to a register.
 *
 * @param reg The register to load the value to.
 * @param sym The variable to load the value from.
 */
void mips_load_from_var_i(const char* reg, const char* sym) {
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "lw %s, %s", reg, sym);
    add_instruction(buffer);
}

/**
 * Load the FLOAT value of a variable to a register.
 *
 * @param reg The register to load the value to.
 * @param sym The variable to load the value from.
 */
void mips_load_from_var_f(const char* reg, const char* sym) {
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "l.s %s, %s", reg, sym);
    add_instruction(buffer);
}

/**
 * Save the INTEGER value of a register to a variable.
 *
 * @param reg_src The register to save the value from.
 * @param sym The variable to save the value to.
 */
void mips_save_reg_to_var_i(const char* reg_src, const char* sym) {
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "sw %s, %s", reg_src, sym);
    add_instruction(buffer);
}

/**
 * Save the FLOAT value of a register to a variable.
 *
 * @param reg_src The register to save the value from.
 * @param sym The variable to save the value to.
 */
void mips_save_reg_to_var_f(const char* reg_src, const char* sym) {
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "s.s %s, %s", reg_src, sym);
    add_instruction(buffer);
}

/**
 * Add an operation to the current function, the result will be INTEGER.
 * Ex: add, mul, sub, div.
 * @param reg_dest The destination register.
 * @param reg1 The first register.
 * @param reg2 The second register.
 * @param op The operation to perform.
 */
void mips_add_operation_i(const char* reg_dest, const char* reg1, const char* reg2, const op_type op) {
    char instr[INSTR_SIZE] = {0};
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

/**
 * Add an operation to the current function, the result will be FLOAT.
 * Ex: add, mul, sub, div.
 * @param reg_dest The destination register.
 * @param reg1 The first register.
 * @param reg2 The second register.
 * @param op The operation to perform.
 */
void mips_add_operation_f(const char* reg_dest, const char* reg1, const char* reg2, const op_type op) {
    char instr[INSTR_SIZE] = {0};
    switch (op) {
    case OP_MULT:
        snprintf(instr, sizeof(instr), "mul.s %s, %s, %s", reg_dest, reg1, reg2);
        break;
    case OP_DIV:
        snprintf(instr, sizeof(instr), "div.s %s, %s, %s", reg_dest, reg1, reg2);
        break;
    case OP_MINUS:
        snprintf(instr, sizeof(instr), "sub.s %s, %s, %s", reg_dest, reg1, reg2);
        break;
    case OP_PLUS:
        snprintf(instr, sizeof(instr), "add.s %s, %s, %s", reg_dest, reg1, reg2);
        break;
    }
    add_instruction(instr);
}

/**
 * Add 1 to a register.
 *
 * @param reg The register to add 1 to.
 */
void mips_add_1_to_reg(const char* reg) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "addi %s, %s, 1", reg, reg);
    add_instruction(instr);
}

/**
 * Load the address of a symbol in a register.
 *
 * @param reg The register to load the address to.
 * @param sym_entry The symbol entry to load the address from.
 */
void mips_load_sym_addr_in_reg(const char* reg, const sym* sym_entry) {
    char instr[INSTR_SIZE] = {0};
    switch (sym_entry->type) {
    case VT_ARRAY:
        if (sym_entry->sym_info.sym_array.known_size) {
            snprintf(instr, sizeof(instr), "la %s, %s", reg, sym_entry->sym);
        } else {
            snprintf(instr, sizeof(instr), "lw %s, %s", reg, sym_entry->sym);
        }
        break;
    }
    add_instruction(instr);
}

/**
 * Convert an INTEGER to a FLOAT.
 * 
 * @param int_reg The register containing the INTEGER value.
 * @param float_reg The register to store the FLOAT value.
 */
void mips_convert_int_to_float(const char* int_reg, const char* float_reg) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "mtc1 %s, %s", int_reg, float_reg);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "cvt.s.w %s, %s", float_reg, float_reg);
    add_instruction(instr);
}

/**
 * Convert a FLOAT to an INTEGER.
 * 
 * @param float_reg The register containing the FLOAT value.
 * @param int_reg The register to store the INTEGER value.
 */
void mips_convert_float_to_int(const char* float_reg, const char* int_reg) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "trunc.w.s %s, %s", float_reg, float_reg);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "mfc1 %s, %s", int_reg, float_reg);
    add_instruction(instr);
}

/**
 * Save a FLOAT value of a register to an address.
 *
 * @param reg_addr The address to save the value to.
 * @param reg_value The register to save the value from.
 */
void mips_save_reg_to_addr_f(const char* reg_addr, const char* reg_value) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "s.s %s, 0(%s)", reg_value, reg_addr);
    add_instruction(instr);
}

/**
 * Load a FLOAT value from an address to a register.
 *
 * @param reg_addr The address to load the value from.
 * @param reg_value The register to load the value to.
 */
void mips_load_addr_in_reg_f(const char* reg_addr, const char* reg_value) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "l.s %s, 0(%s)", reg_value, reg_addr);
    add_instruction(instr);
}

/**
 * Add a function to the output. 
 *
 * WARNING: this function will strdup its parameter.
 * @param name The name of the function.
 */
void mips_add_function(const char* name) {
    if (limit_reached(output->functions.nb, "Function", MAX_DATA)) return;

    const int idx = output->functions.nb;
    output->functions.functions[idx].name = strdup(name);
    output->functions.functions[idx].nb = 0;
    output->functions.nb++;
}

/**
 * Set the current function to the one with the given name.
 * If the name is "Main" it will set the current function to the main function.
 * If the function doesn't exist, it will set the current function to NULL.
 *
 * @param name The name of the function.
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
 * Call a function with the given name.
 *
 * @param name The name of the function to call.
 */
void mips_call_function(const char* name) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "jal %s", name);
    add_instruction(instr);
}

/**
 * Add instructions to the current function to save the return address.
 */
void mips_restore_ra(void) {
    add_instruction("lw $ra, 0($sp)");
    add_instruction("addi $sp, $sp, 4");
}

/**
 * Add a return instruction to the current function.
 */
void mips_add_return(void) {
    add_instruction("jr $ra");
}

/**
 * Add a label to the current function.
 *
 * @param label The label to add.
 */
void mips_declare_label(const char* label) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "%s:", label);
    add_instruction(instr);
}

/**
 * Generate instructions to compare two INTEGER values and jump to a label if reg1 > reg2.
 *
 * @param reg1 The first register to compare.
 * @param reg2 The second register to compare.
 * @param label The label to jump to if the reg1 > reg2.
 */
void mips_gt_to_label(const char* reg1, const char* reg2, const char* label) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "bgt %s, %s, %s", reg1, reg2, label);
    add_instruction(instr);
}

/**
 * Generate instructions to jump to a label.
 *
 * @param label The label to jump to.
 */
void mips_jump_to_label(const char* label) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "j %s", label);
    add_instruction(instr);
}

/**
 * Generate instruction to print a newline.
 */
void mips_print_newline(void) {
    add_instruction("li $v0, 4");
    add_instruction("la $a0, newline");
    add_syscall();
}

/**
 * Generate instructions to print a string.
 * 
 * @param sym The symbol of the string to print.
 */
void mips_print_str(char* sym) {
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "la $a0, %s", sym);
    add_instruction("li $v0, 4");
    add_instruction(instr);
    add_syscall();
    mips_print_newline();
}

/**
 * Generate instructions to print a variable. It will check the type of the variable.
 * 
 * @param sym_entry The symbol entry of the variable to print.
 */
void mips_print_var(const sym* sym_entry) {
    char instr[INSTR_SIZE] = {0};
    if (sym_entry->type == VT_INT) {
        snprintf(instr, sizeof(instr), "lw $a0, %s", sym_entry->sym);
        add_instruction(instr);
        add_instruction("li $v0, 1");
        add_syscall();
    } else if (sym_entry->type == VT_FLOAT) {
        snprintf(instr, sizeof(instr), "l.s $f12, %s", sym_entry->sym);
        add_instruction(instr);
        add_instruction("li $v0, 2");
        add_syscall();
    }
    mips_print_newline();
}

void mips_read_var(const sym* entry) {
    char read_instr[INSTR_SIZE] = {0};
    char store_instr[INSTR_SIZE] = {0};
    if (entry->type == VT_FLOAT) {
        snprintf(read_instr, sizeof(read_instr), "li $v0, 6");
        snprintf(store_instr, sizeof(store_instr), "s.s $f0, %s", entry->sym);
    } else if (entry->type == VT_INT) {
        snprintf(read_instr, sizeof(read_instr), "li $v0, 5");
        snprintf(store_instr, sizeof(store_instr), "sw $v0, %s", entry->sym);
    }
    add_instruction(read_instr);
    add_syscall();
    add_instruction(store_instr);
}

/**
 * Print a FLOAT value of a register.
 *
 * @param reg The register containing the value to print.
 */
void mips_print_value_from_reg_f(const char* reg) {
    mips_move_f("$f12", reg);
    add_instruction("li $v0, 2");
    add_syscall();
    mips_print_newline();
}

/**
 * Generate the mips code to allocate an array. It will load the size of the array in $a0, call the syscall 9
 * and store the address of the array in the symbol.
 *
 * @param symbol The symbol of the array.
 * @param reg_with_size The register containing the size of the array.
 */
void mips_alloc_array(const char* symbol, const char* reg_with_size) {
    if (strcmp(reg_with_size, "$a0") != 0) {
        mips_move_i("$a0", reg_with_size);
    }
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "li $v0, 9");
    add_instruction(instr);
    add_syscall();
    snprintf(instr, sizeof(instr), "sw $v0, %s", symbol);
    add_instruction(instr);
}

/**
 * Generate the mips code to add a comparison instruction for INTEGER.
 *
 * @param reg1 The first register to compare.
 * @param reg2 The second register to compare.
 * @param cmp The comparison type.
 * @param label The label to jump to if the comparison is true.
 */
void mips_add_comparison_i(const char* reg1, const char* reg2, const cmp_type cmp, const char* label)
{
    char instr[INSTR_SIZE] = {0};
    switch (cmp) {
    case CMP_EQUAL:
        snprintf(instr, sizeof(instr), "beq %s, %s, %s", reg1, reg2, label);
        break;
    case CMP_NOT_EQUAL:
        snprintf(instr, sizeof(instr), "bne %s, %s, %s", reg1, reg2, label);
        break;
    case CMP_LESS:
        snprintf(instr, sizeof(instr), "blt %s, %s, %s", reg1, reg2, label);
        break;
    case CMP_LESS_EQUAL:
        snprintf(instr, sizeof(instr), "ble %s, %s, %s", reg1, reg2, label);
        break;
    case CMP_GREATER:
        snprintf(instr, sizeof(instr), "bgt %s, %s, %s", reg1, reg2, label);
        break;
    case CMP_GREATER_EQUAL:
        snprintf(instr, sizeof(instr), "bge %s, %s, %s", reg1, reg2, label);
        break;
    }
    add_instruction(instr);
}

/**
 * Generate the mips code to add a comparison instruction for FLOAT.
 *
 * @param reg1 The first register to compare.
 * @param reg2 The second register to compare.
 * @param cmp The comparison type.
 * @param label The label to jump to if the comparison is true.
 */
void mips_add_comparison_f(const char* reg1, const char* reg2, const cmp_type cmp, const char* label)
{
    char instr[INSTR_SIZE] = {0};
    switch (cmp) {
    case CMP_EQUAL:
        snprintf(instr, sizeof(instr), "c.eq.s %s, %s", reg1, reg2);
        break;
    case CMP_NOT_EQUAL:
        snprintf(instr, sizeof(instr), "c.eq.s %s, %s", reg1, reg2);
        break;
    case CMP_LESS:
        snprintf(instr, sizeof(instr), "c.lt.s %s, %s", reg1, reg2);
        break;
    case CMP_LESS_EQUAL:
        snprintf(instr, sizeof(instr), "c.le.s %s, %s", reg1, reg2);
        break;
    case CMP_GREATER:
        snprintf(instr, sizeof(instr), "c.lt.s %s, %s", reg2, reg1);
        break;
    case CMP_GREATER_EQUAL:
        snprintf(instr, sizeof(instr), "c.le.s %s, %s", reg2, reg1);
        break;
    }
    add_instruction(instr);
    if (cmp == CMP_NOT_EQUAL) {
        snprintf(instr, sizeof(instr), "bc1f %s", label);
    } else {
        snprintf(instr, sizeof(instr), "bc1t %s", label);
    }
}

/**
 * Give the MIPS string representation of a var_type.
 * 
 * @param type The var_type to convert.
 * @return The string representation of the var_type.
 */
char *var_type_to_mips_type(const var_type type) {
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
 * Check if the limit of a segment has been reached. If it is the case, it will log an error.
 * 
 * @param nb The current number of elements in the segment.
 * @param element The name of the element.
 * @param max The maximum number of elements in the segment.
 * @return true if the limit has been reached, false otherwise.
 */
bool limit_reached(const int nb, char* element, const int max) {
    if (nb >= max) {
        error_logger_add(ERR_SEGMENT_LIMIT_REACHED, element, max);
        return true;
    }
    return false;
}

/**
 * Add an instruction to the current function.
 * 
 * @param instr The instruction to add.
 */
void add_instruction(const char* instr) {
    if (limit_reached(current_function->nb, "Intruction", MAX_INSTR)) return;
    current_function->instr[current_function->nb++] = strdup(instr);
}

void add_syscall(void) {
    add_instruction("syscall");
}

void write_data_segment(FILE* file) {
    fprintf(file, ".data\n");
    for (int i = 0; i < output->data.nb; i++) {
        if (output->data.special[i] != NULL) {
            fprintf(file, "%s\n", output->data.special[i]);
        }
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
        const mips_func* func = &output->functions.functions[i];
        fprintf(file, "%s:\n", func->name);

        if (func->has_calls) {
            fprintf(file, "    addi $sp, $sp, -4\n");
            fprintf(file, "    sw $ra, 0($sp)\n");
        }

        for (int j = 0; j < func->nb; j++) {
            if (strchr(func->instr[j], ':') != NULL) {
                fprintf(file, "%s\n", func->instr[j]);
            } else {
                fprintf(file, "    %s\n", func->instr[j]);
            }
        }
    }
}

void write_main(FILE* file) {
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.nb; i++) {
        if (strchr(output->main.instr[i], ':') != NULL) {
            fprintf(file, "%s\n", output->main.instr[i]);
        } else {
            fprintf(file, "    %s\n", output->main.instr[i]);
        }
    }
    fprintf(file, "    li $v0, 10\n");
    fprintf(file, "    syscall\n");
}