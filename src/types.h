#ifndef TYPES_H
#define TYPES_H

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
    VT_LABEL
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
    QK_PLUS,
    QK_MINUS,
    QK_UMINUS,
    QK_MULT,
    QK_DIV,
    QK_MOD,
    QK_COPY,
    QK_CALL,
    QK_CALLPRINT,
    QK_CALLPRINTSTR,
    QK_CALLREAD,
    QK_GOTO,
    QK_CMP_GT,
    QK_CMP_LT,
    QK_CMP_GE,
    QK_CMP_LE,
    QK_CMP_EQ,
    QK_CMP_NE,
    QK_LABEL,
    QK_RESERVE_STACK,
    QK_COPY_TO_STACK,
    QK_RESTORE_STACK,
    QK_RESTORE_VAR_STACK,
    QK_RESTORE_RA,
    QK_SAVE_RA,
    QK_RETURN,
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

#endif // TYPES_H