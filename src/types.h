#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>

typedef enum var_type { 
    VT_INT,
    VT_FLOAT,
    VT_FUNC
} var_type;

typedef enum op_type {
    OP_PLUS,
    OP_MINUS,
    OP_DIV,
    OP_MULT,
    OP_MOD,
    OP_EQUAL
} op_type;

typedef enum args_type { 
    ARGS_IN, 
    ARGS_OUT, 
    ARGS_INOUT 
} args_type;

typedef struct expr {
    var_type type;
    union {
        int ival;
        float fval;
        char* sval;
    } value;
    bool calculated;
} expr;

char* args_type_to_string(args_type type);
char* var_type_to_string(var_type type);
char* op_type_to_string(op_type type);

float float_value_of_expr(const expr* expr);
int int_value_of_expr(const expr* expr);

#endif // TYPES_H