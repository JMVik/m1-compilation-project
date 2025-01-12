#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>

typedef enum var_type
{
    VT_INT,
    VT_FLOAT,
    VT_FUNCTION,
    VT_ARRAY,
    VT_CONSTANT_INT,
    VT_CONSTANT_FLOAT,
    VT_STRING,
    VT_TEMP_INT,
    VT_TEMP_FLOAT,
    VT_LABEL,
    VT_ARRAY_REF,
} var_type;

typedef enum cmp_type
{
    CMP_EQUAL,
    CMP_NOT_EQUAL,
    CMP_LESS,
    CMP_LESS_EQUAL,
    CMP_GREATER,
    CMP_GREATER_EQUAL
} cmp_type;

typedef enum op_type
{
    OP_PLUS,
    OP_MINUS,
    OP_DIV,
    OP_MULT,
    OP_MOD,
    OP_EQUAL,
    OP_UMINUS
} op_type;

typedef enum quad_kind
{
    QK_PLUS,                // (PLUS, res, left, right)
    QK_MINUS,               // (MINUS, res, left, right)
    QK_UMINUS,              // (UMINUS, res, left, NULL)
    QK_MULT,                // (MULT, res, left, right)
    QK_DIV,                 // (DIV, res, left, right)
    QK_MOD,                 // (MOD, res, left, right)
    QK_COPY,                // (COPY, res, sym, NULL)
    QK_CALL,                // (CALL, func, NULL, NULL)
    QK_CALLPRINT,           // (CALLPRINT, var, NULL, NULL)
    QK_CALLPRINTSTR,        // (CALLPRINTSTR, var, NULL, NULL)
    QK_CALLREAD,            // (CALLREAD, var, NULL, NULL)
    QK_GOTO,                // (GOTO, label, NULL, NULL)
    QK_CMP_GT,              // (CMP_GT, left, right, label)
    QK_CMP_LT,              // (CMP_LT, left, right, label)
    QK_CMP_GE,              // (CMP_GE, left, right, label)
    QK_CMP_LE,              // (CMP_LE, left, right, label)
    QK_CMP_EQ,              // (CMP_EQ, left, right, label)
    QK_CMP_NE,              // (CMP_NE, left, right, label)
    QK_LABEL,               // (LABEL, label, NULL, NULL)
    QK_RESERVE_STACK,       // (RESERVE_STACK, size, NULL, NULL)
    QK_COPY_TO_STACK,       // (COPY_TO_STACK, sym, offset, NULL)
    QK_RESTORE_STACK,       // (RESTORE_STACK, size, NULL, NULL)
    QK_RESTORE_VAR_STACK,   // (RESTORE_VAR_STACK, sym, offset, NULL)
    QK_RESTORE_RA,          // (RESTORE_RA, NULL, NULL, NULL)
    QK_SAVE_RA,             // (SAVE_RA, NULL, NULL, NULL)
    QK_RETURN,              // (RETURN, NULL, NULL, NULL)
    QK_ADDR_GET_VALUE,      // (ADDR_GET_VALUE, res, addr, NULL)
    QK_ADDR_SET_VALUE,      // (ADDR_SET_VALUE, value, addr, NULL)
    QK_COMPUTE_ADDR_OFFSET, // (COMPUTE_ADDR_OFFSET, res, array, index)
    QK_ALLOC_ARRAY,         // (ALLOC_ARRAY, array, NULL, NULL)
    QK_TEMP_FREE,           // (TEMP_FREE, temp, NULL, NULL)
    QK_CONVERT_TO_FLOAT,    // (CONVERT_TO_FLOAT, res, sym, NULL)
    QK_MSG,                 // (MSG, sym_msg, NULL, NULL)
    QK_IGNORE,              // (IGNORE, ?, ?, ?)
} quad_kind;

typedef enum args_type
{
    ARGS_IN,
    ARGS_OUT,
    ARGS_INOUT
} args_type;

quad_kind op_type_to_quad_kind(op_type type);
quad_kind cmp_type_to_quad_kind(cmp_type type);
op_type quad_kind_to_op_type(quad_kind kind);
cmp_type quad_kind_to_cmp_type(quad_kind kind);

char *var_type_to_string(var_type type);
char *quad_kind_to_string(quad_kind kind);

typedef struct expr_calls_stack
{
    int size;
    int capacity;
    int* indexes_start_expr;
    bool* layer_has_calls;
} expr_calls_stack;

expr_calls_stack* expr_calls_stack_init(void);
void expr_calls_stack_free(const expr_calls_stack* stack);
void expr_calls_stack_push(expr_calls_stack* stack, int index);

#endif // TYPES_H