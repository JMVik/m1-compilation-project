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

typedef struct expr expr;

typedef struct expr {
    var_type type;
    union {
        union {
            int ival;
            float fval;
            char* sval;
        } value;
        struct { 
            expr* expr1;
            expr* expr2;
            op_type op;
        } sub_expr;
    } expr_info;
    bool computable;
    bool has_sub_expr;
} expr;

char* args_type_to_string(args_type type);
char* var_type_to_string(var_type type);
char* op_type_to_string(op_type type);

float float_value_of_expr(const expr* expr);
int int_value_of_expr(const expr* expr);
char* string_value_of_expr(const expr* expr);
void free_expr(expr* expr);

#endif // TYPES_H