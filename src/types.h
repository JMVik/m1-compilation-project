#ifndef TYPES_H
#define TYPES_H

typedef enum var_type
{
    VT_INT,
    VT_FLOAT,
    VT_FUNCTION,
    VT_ARRAY,
    VT_CONSTANT,
    VT_STRING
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
    OP_EQUAL
} op_type;

char *var_type_to_string(var_type type);

#endif // TYPES_H