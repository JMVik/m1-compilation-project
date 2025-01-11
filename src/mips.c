#include "mips.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define MIPS_DATA_INIT_CAPACITY 128
#define MIPS_TEXT_INIT_CAPACITY 32
#define MIPS_FUNC_INIT_CAPACITY 128
#define MIPS_GLOBL_INIT_CAPACITY 32
#define MIPS_FUNCTIONS_INIT_CAPACITY 32

#define INSTR_SIZE 128
#define NEW_LINE_SYMBOL "__newline"
#define SPACE "__space"

mips_output *output = NULL;
mips_func *mips_current_function = NULL;

static void add_instruction(const char *instr);
static void add_syscall(void);
static void write_data_segment(FILE *file);
static void write_text_segment(FILE *file);
static void write_globl_segment(FILE *file);
static void write_functions(FILE *file);
static void write_main(FILE *file);

void mips_create_output(void)
{
    output = malloc(sizeof(mips_output));
    if (output == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Failed to allocate memory for mips_output.\n");
        exit(EXIT_FAILURE);
    }

    output->data.size = 0;
    output->data.capacity = MIPS_DATA_INIT_CAPACITY;
    output->data.symbols = malloc(output->data.capacity * sizeof(char *));
    output->data.types = malloc(output->data.capacity * sizeof(char *));
    output->data.values = malloc(output->data.capacity * sizeof(char *));
    output->data.specials = malloc(output->data.capacity * sizeof(char *));
    if (output->data.symbols == NULL || output->data.types == NULL || output->data.values == NULL || output->data.specials == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Failed to allocate memory for mips_output data.\n");
        exit(EXIT_FAILURE);
    }

    output->text.size = 0;
    output->text.capacity = MIPS_TEXT_INIT_CAPACITY;
    output->text.symbols = malloc(output->text.capacity * sizeof(char *));
    if (output->text.symbols == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Failed to allocate memory for mips_output text.\n");
        exit(EXIT_FAILURE);
    }

    output->globl.size = 0;
    output->globl.capacity = MIPS_GLOBL_INIT_CAPACITY;
    output->globl.symbols = malloc(output->globl.capacity * sizeof(char *));
    if (output->globl.symbols == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Failed to allocate memory for mips_output globl.\n");
        exit(EXIT_FAILURE);
    }

    output->main.size = 0;
    output->main.capacity = MIPS_FUNC_INIT_CAPACITY;
    output->main.instr = malloc(output->main.capacity * sizeof(char *));
    output->main.name = strdup("Main");
    if (output->main.instr == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Failed to allocate memory for mips_output main.\n");
        exit(EXIT_FAILURE);
    }

    output->functions.size = 0;
    output->functions.capacity = MIPS_FUNCTIONS_INIT_CAPACITY;
    output->functions.functions = malloc(output->functions.capacity * sizeof(mips_func));
    if (output->functions.functions == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Failed to allocate memory for mips_output functions.\n");
        exit(EXIT_FAILURE);
    }

    mips_add_data(NEW_LINE_SYMBOL, ".asciiz", "\"\\n\"");
    mips_add_data(SPACE, ".asciiz", "\" \"");
}

void mips_free(void)
{
    if (output == NULL)
        return;

    for (int i = 0; i < output->data.size; i++)
    {
        free(output->data.symbols[i]);
        free(output->data.types[i]);
        free(output->data.values[i]);
        free(output->data.specials[i]);
    }
    free(output->data.symbols);
    free(output->data.types);
    free(output->data.values);
    free(output->data.specials);

    for (int i = 0; i < output->text.size; i++)
        free(output->text.symbols[i]);
    free(output->text.symbols);

    for (int i = 0; i < output->globl.size; i++)
        free(output->globl.symbols[i]);
    free(output->globl.symbols);

    for (int i = 0; i < output->main.size; i++)
        free(output->main.instr[i]);
    free(output->main.instr);
    free(output->main.name);

    for (int i = 0; i < output->functions.size; i++)
    {
        for (int j = 0; j < output->functions.functions[i].size; j++)
            free(output->functions.functions[i].instr[j]);
        free(output->functions.functions[i].instr);
        free(output->functions.functions[i].name);
    }
    free(output->functions.functions);

    free(output);
    output = NULL;
}

void mips_write_to_file(const char *filename)
{
    FILE *file = fopen(filename, "w");
    if (file == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Error opening file %s\n", filename);
        exit(EXIT_FAILURE);
    }
    write_data_segment(file);
    write_text_segment(file);
    write_globl_segment(file);
    write_main(file);
    write_functions(file);
    fclose(file);
}

static void mips_data_realloc(void) {
    output->data.capacity *= 2;
    char **new_symbols = realloc(output->data.symbols, output->data.capacity * sizeof(char *));
    char **new_types = realloc(output->data.types, output->data.capacity * sizeof(char *));
    char **new_values = realloc(output->data.values, output->data.capacity * sizeof(char *));
    char **new_specials = realloc(output->data.specials, output->data.capacity * sizeof(char *));
    if (new_symbols == NULL || new_types == NULL || new_values == NULL || new_specials == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Failed to reallocate memory for mips_output data.\n");
        exit(EXIT_FAILURE);
    }
    output->data.symbols = new_symbols;
    output->data.types = new_types;
    output->data.values = new_values;
    output->data.specials = new_specials;
}

void mips_add_data(const char *symbol, const char *type, const char *value)
{
    if (output->data.size >= output->data.capacity)
        mips_data_realloc();
    output->data.symbols[output->data.size] = strdup(symbol);
    output->data.types[output->data.size] = strdup(type);
    output->data.values[output->data.size] = strdup(value);
    output->data.specials[output->data.size] = NULL;
    output->data.size++;
}

void mips_add_data_special(const char *symbol, const char *type, const char *value, const char *special)
{
    if (output->data.size >= output->data.capacity)
        mips_data_realloc();
    output->data.symbols[output->data.size] = strdup(symbol);
    output->data.types[output->data.size] = strdup(type);
    output->data.values[output->data.size] = strdup(value);
    output->data.specials[output->data.size] = strdup(special);
    output->data.size++;
}

void mips_assign_reg_i(const char *reg, const int value)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "li %s, %d", reg, value);
    add_instruction(instr);
}

void mips_assign_reg_f(const char *reg, const float value)
{
    char instr[INSTR_SIZE] = {0};

#if DEBUG
    snprintf(instr, sizeof(instr), "# Loading %f into %s", value, reg);
    add_instruction(instr);
#endif

    int int_value;
    memcpy(&int_value, &value, sizeof(float));
    snprintf(instr, sizeof(instr), "lui $s1, 0x%x", (int_value >> 16) & 0xFFFF);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "ori $s1, $s1, 0x%x", int_value & 0xFFFF);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "mtc1 $s1, %s", reg);
    add_instruction(instr);
}

void mips_load_from_var_i(const char *reg, const char *symbol)
{
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "lw %s, %s", reg, symbol);
    add_instruction(buffer);
}

void mips_load_from_var_f(const char *reg, const char *symbol)
{
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "l.s %s, %s", reg, symbol);
    add_instruction(buffer);
}

void mips_load_sym_addr_in_reg(const char *reg, const char *symbol)
{
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "la %s, %s", reg, symbol);
    add_instruction(buffer);
}

void mips_load_sym_word_in_reg(const char *reg, const char *symbol)
{
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "lw %s, %s", reg, symbol);
    add_instruction(buffer);
}

void mips_load_addr_in_reg_f(const char *reg_addr, const char *reg_value)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "l.s %s, 0(%s)", reg_value, reg_addr);
    add_instruction(instr);
}

void mips_save_reg_to_addr_f(const char *reg_addr, const char *reg_value)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "s.s %s, 0(%s)", reg_value, reg_addr);
    add_instruction(instr);
}

void mips_save_reg_to_var_i(const char *reg, const char *symbol)
{
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "sw %s, %s", reg, symbol);
    add_instruction(buffer);
}

void mips_save_reg_to_var_f(const char *reg, const char *symbol)
{
    char buffer[INSTR_SIZE] = {0};
    snprintf(buffer, sizeof(buffer), "s.s %s, %s", reg, symbol);
    add_instruction(buffer);
}

void mips_move_i(const char *reg_dest, const char *reg_src)
{
    if (strcmp(reg_dest, reg_src) == 0)
        return;
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "move %s %s", reg_dest, reg_src);
    add_instruction(instr);
}

void mips_move_f(const char *reg_dest, const char *reg_src)
{
    if (strcmp(reg_dest, reg_src) == 0)
        return;
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "mov.s %s %s", reg_dest, reg_src);
    add_instruction(instr);
}

void mips_add_operation_i(const char *reg_dest, const char *reg1, const char *reg2, const op_type op)
{
    char instr[INSTR_SIZE] = {0};
    switch (op)
    {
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
    case OP_MOD:
        snprintf(instr, sizeof(instr), "rem %s, %s, %s", reg_dest, reg1, reg2);
        break;
    }
    add_instruction(instr);
}

void mips_add_operation_f(const char *reg_dest, const char *reg1, const char *reg2, const op_type op)
{
    char instr[INSTR_SIZE] = {0};
    switch (op)
    {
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
    case OP_MOD:
        fprintf(stderr, "MIPS_ERROR : Operation MOD not supported for float.\n");
        return;
    }
    add_instruction(instr);
}

void mips_add_comparison_i(const char *reg1, const char *reg2, const char *label, const cmp_type cmp)
{
    char instr[INSTR_SIZE] = {0};
    switch (cmp)
    {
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

void mips_add_comparison_f(const char *reg1, const char *reg2, const char *label, const cmp_type cmp)
{
    char instr[INSTR_SIZE] = {0};
    switch (cmp)
    {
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

    if (cmp == CMP_NOT_EQUAL)
        snprintf(instr, sizeof(instr), "bc1f %s", label);
    else
        snprintf(instr, sizeof(instr), "bc1t %s", label);
    add_instruction(instr);
}

void mips_convert_int_to_float(const char *reg_int, const char *reg_float)
{
    char instr[INSTR_SIZE] = {0};

#if DEBUG
    snprintf(instr, sizeof(instr), "# Converting int to float, %s to %s", reg_int, reg_float);
    add_instruction(instr);
#endif

    snprintf(instr, sizeof(instr), "mtc1 %s, %s", reg_int, reg_float);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "cvt.s.w %s, %s", reg_float, reg_float);
    add_instruction(instr);
}

void mips_convert_float_to_int(const char *reg_float, const char *reg_int)
{
    char instr[INSTR_SIZE] = {0};

#if DEBUG
    snprintf(instr, sizeof(instr), "# Converting float to int, %s to %s", reg_float, reg_int);
    add_instruction(instr);
#endif

    snprintf(instr, sizeof(instr), "trunc.w.s %s, %s", reg_float, reg_float);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "mfc1 %s, %s", reg_int, reg_float);
    add_instruction(instr);
}

void mips_add_function(const char *name)
{
    if (strcmp(name, "Main") == 0)
        return;

    mips_func *func = &output->functions.functions[output->functions.size];
    func->name = strdup(name);
    func->size = 0;
    func->capacity = MIPS_FUNC_INIT_CAPACITY;
    func->instr = malloc(func->capacity * sizeof(char *));
    if (func->instr == NULL)
    {
        fprintf(stderr, "MIPS_ERROR : Failed to allocate memory for mips_func instr.\n");
        exit(EXIT_FAILURE);
    }
    output->functions.size++;
}

void mips_set_current_function(const char *name)
{
    if (strcmp(name, "Main") == 0)
    {
        mips_current_function = &output->main;
        return;
    }

    for (int i = 0; i < output->functions.size; i++)
    {
        if (strcmp(output->functions.functions[i].name, name) == 0)
        {
            mips_current_function = &output->functions.functions[i];
            return;
        }
    }

    fprintf(stderr, "MIPS_ERROR : Function %s not found.\n", name);
    exit(EXIT_FAILURE);
}

void mips_call_function(const char *name)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "jal %s", name);
    add_instruction(instr);
}

void mips_declare_label(const char *label)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "%s:", label);
    add_instruction(instr);
}

void mips_jump_to_label(const char *label)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "j %s", label);
    add_instruction(instr);
}

void mips_add_return(void)
{
    add_instruction("jr $ra");
}

void mips_alloc_array(const char *reg_with_size, const char *symbol)
{
    char instr[INSTR_SIZE] = {0};
#if DEBUG
    snprintf(instr, sizeof(instr), "# Allocating array %s with size in %s", symbol, reg_with_size);
    add_instruction(instr);
#endif
    snprintf(instr, sizeof(instr), "li $v0, 9");
    add_instruction(instr);
    mips_move_i("$a0", reg_with_size);
    snprintf(instr, sizeof(instr), "syscall");
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "sw $v0, %s", symbol);
    add_instruction(instr);
}

void mips_reserve_stack(const int bytes)
{
    if (bytes == 0)
        return;

    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "sub $sp, $sp, %d", bytes);
    add_instruction(instr);
}

void mips_restore_stack(const int bytes)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "add $sp, $sp, %d", bytes);
    add_instruction(instr);
}

void mips_save_ra(void)
{
    add_instruction("sw $ra, 0($sp)");
}

void mips_restore_ra(void)
{
    add_instruction("lw $ra, 0($sp)");
}

void mips_save_to_stack_i(const char *name, const int offset)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "lw $t0, %s", name);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "sw $t0, %d($sp)", offset);
    add_instruction(instr);
}

void mips_save_to_stack_f(const char *name, const int offset)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "l.s $f0, %s", name);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "s.s $f0, %d($sp)", offset);
    add_instruction(instr);
}

void mips_save_value_to_stack_i(const int value, const int offset)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "li $t0, %d", value);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "sw $t0, %d($sp)", offset);
    add_instruction(instr);
}

void mips_save_value_to_stack_f(const float value, const int offset)
{
    char instr[INSTR_SIZE] = {0};

    // Pour sauvegarder un float sur la pile en MIPS:
    // 1. On doit d'abord le convertir en sa représentation binaire 32-bit IEEE 754
    // 2. On utilise memcpy pour extraire cette représentation dans un entier
    // 3. On charge ce pattern de bits dans un registre avec lui et ori
    // 4. Enfin on peut le sauver sur la pile
    
    int int_value;
    memcpy(&int_value, &value, sizeof(float));
    snprintf(instr, sizeof(instr), "lui $s1, 0x%x", (int_value >> 16) & 0xFFFF);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "ori $s1, $s1, 0x%x", int_value & 0xFFFF);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "sw $s1, %d($sp)", offset);
    add_instruction(instr);
}

void mips_save_reg_to_stack_i(const char *reg, const int offset)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "sw %s, %d($sp)", reg, offset);
    add_instruction(instr);
}

void mips_save_reg_to_stack_f(const char* reg, const int offset)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "s.s %s, %d($sp)", reg, offset);
    add_instruction(instr);
}

void mips_restore_var_from_stack_i(const char *name, const int offset)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "lw $t0, %d($sp)", offset);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "sw $t0, %s", name);
    add_instruction(instr);
}

void mips_restore_var_from_stack_f(const char *name, const int offset)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "l.s $f0, %d($sp)", offset);
    add_instruction(instr);
    snprintf(instr, sizeof(instr), "s.s $f0, %s", name);
    add_instruction(instr);
}

void mips_restore_reg_from_stack_i(const char *reg, const int offset)
{
    char instr[INSTR_SIZE] = {0};
    snprintf(instr, sizeof(instr), "lw %s, %d($sp)", reg, offset);
    add_instruction(instr);
}

void mips_print_str(const char *symbol, bool newline)
{
    char instr[INSTR_SIZE] = {0};
#if DEBUG
    snprintf(instr, sizeof(instr), "# Printing string %s", symbol);
    add_instruction(instr);
#endif
    snprintf(instr, sizeof(instr), "la $a0, %s", symbol);
    add_instruction("li $v0, 4");
    add_instruction(instr);
    add_syscall();
    newline ? mips_print_newline() : mips_print_space();
}

void mips_print_newline(void)
{
#if DEBUG
    add_instruction("# Printing newline");
#endif

    add_instruction("li $v0, 4");
    add_instruction("la $a0, " NEW_LINE_SYMBOL);
    add_syscall();
}

void mips_print_space(void)
{
    add_instruction("li $v0, 4");
    add_instruction("la $a0, " SPACE);
    add_syscall();
}

void mips_print_id_i(const char *symbol)
{
    char instr[INSTR_SIZE] = {0};
#if DEBUG
    snprintf(instr, sizeof(instr), "# Printing integer var %s", symbol);
    add_instruction(instr);
#endif
    snprintf(instr, sizeof(instr), "lw $a0, %s", symbol);
    add_instruction(instr);
    add_instruction("li $v0, 1");
    add_syscall();
    mips_print_newline();
}

void mips_print_id_f(const char *symbol)
{
    char instr[INSTR_SIZE] = {0};
#if DEBUG
    snprintf(instr, sizeof(instr), "# Printing float var %s", symbol);
    add_instruction(instr);
#endif
    snprintf(instr, sizeof(instr), "l.s $f12, %s", symbol);
    add_instruction(instr);
    add_instruction("li $v0, 2");
    add_syscall();
    mips_print_newline();
}

void mips_read_var_i(const char *symbol)
{
    char read_instr[INSTR_SIZE] = {0};
    char store_instr[INSTR_SIZE] = {0};
#if DEBUG
    snprintf(read_instr, sizeof(read_instr), "# Reading integer into var %s", symbol);
    add_instruction(read_instr);
#endif
    snprintf(read_instr, sizeof(read_instr), "li $v0, 5");
    snprintf(store_instr, sizeof(store_instr), "sw $v0, %s", symbol);
    add_instruction(read_instr);
    add_syscall();
    add_instruction(store_instr);
}

void mips_read_var_f(const char *symbol)
{
    char read_instr[INSTR_SIZE] = {0};
    char store_instr[INSTR_SIZE] = {0};
#if DEBUG
    snprintf(read_instr, sizeof(read_instr), "# Reading float into var %s", symbol);
    add_instruction(read_instr);
#endif
    snprintf(read_instr, sizeof(read_instr), "li $v0, 6");
    snprintf(store_instr, sizeof(store_instr), "s.s $f0, %s", symbol);
    add_instruction(read_instr);
    add_syscall();
    add_instruction(store_instr);
}

void mips_print_reg_f(const char *reg, bool newline)
{
    char instr[INSTR_SIZE] = {0};
#if DEBUG
    snprintf(instr, sizeof(instr), "# Printing float reg %s", reg);
    add_instruction(instr);
#endif
    mips_move_f("$f12", reg);
    add_instruction("li $v0, 2");
    add_syscall();
    newline ? mips_print_newline() : mips_print_space();
}

void add_instruction(const char *instr)
{
    if (mips_current_function->size == mips_current_function->capacity)
    {
        mips_current_function->capacity *= 2;
        mips_current_function->instr = realloc(mips_current_function->instr, mips_current_function->capacity * sizeof(char *));
        if (mips_current_function->instr == NULL)
        {
            fprintf(stderr, "MIPS_ERROR : Failed to reallocate memory for mips_current_function instr.\n");
            exit(EXIT_FAILURE);
        }
    }
    mips_current_function->instr[mips_current_function->size++] = strdup(instr);
}

void add_syscall(void)
{
    add_instruction("syscall");
}

void write_data_segment(FILE *file)
{
    fprintf(file, ".data\n");
    for (int i = 0; i < output->data.size; i++)
    {
        if (output->data.specials[i] != NULL)
            fprintf(file, "%s\n", output->data.specials[i]);
        fprintf(file, "%s: %s %s\n", output->data.symbols[i], output->data.types[i], output->data.values[i]);
    }
}

void write_text_segment(FILE *file)
{
    fprintf(file, ".text\n");
    for (int i = 0; i < output->text.size; i++)
        fprintf(file, "%s\n", output->text.symbols[i]);
}

void write_globl_segment(FILE *file)
{
    fprintf(file, ".globl main\n");
    for (int i = 0; i < output->globl.size; i++)
        fprintf(file, "%s\n", output->globl.symbols[i]);
}

void write_functions(FILE *file)
{
    for (int i = 0; i < output->functions.size; i++)
    {
        const mips_func *func = &output->functions.functions[i];
        fprintf(file, "%s:\n", func->name);

        for (int j = 0; j < func->size; j++)
        {
            if (strchr(func->instr[j], ':') != NULL || strchr(func->instr[j], '#') != NULL)
                fprintf(file, "%s\n", func->instr[j]);
            else
                fprintf(file, "    %s\n", func->instr[j]);
        }
    }
}

void write_main(FILE *file)
{
    fprintf(file, "main:\n");
    for (int i = 0; i < output->main.size; i++)
    {
        if (strchr(output->main.instr[i], ':') != NULL || strchr(output->main.instr[i], '#') != NULL)
            fprintf(file, "%s\n", output->main.instr[i]);
        else
            fprintf(file, "    %s\n", output->main.instr[i]);
    }
    fprintf(file, "    li $v0, 10\n");
    fprintf(file, "    syscall\n");
}