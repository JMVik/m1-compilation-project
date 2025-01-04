#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>

#define MAX_ITER 10
#define MAX_NB_ARGS 16
#define MAX_DIM 16

typedef enum var_type { 
    VT_INT,
    VT_FLOAT,
    VT_FUNC,
    VT_ARRAY
} var_type;

typedef enum op_type {
    OP_PLUS,
    OP_MINUS,
    OP_DIV,
    OP_MULT,
    OP_MOD,
    OP_EQUAL
} op_type;

typedef enum cmp_type {
    CMP_EQUAL,
    CMP_NOT_EQUAL,
    CMP_LESS,
    CMP_LESS_EQUAL,
    CMP_GREATER,
    CMP_GREATER_EQUAL
} cmp_type;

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
    bool value_updated;
    bool computable;
    bool has_sub_expr;
} expr;

typedef struct dimlist {
    expr* dim[MAX_DIM];
    int nb;
} dimlist;

typedef struct arglist {
    char* sym[MAX_NB_ARGS];
    var_type types[MAX_NB_ARGS];
    dimlist dims[MAX_NB_ARGS];
    int nb;
} arglist;

typedef struct args {
    arglist in;
    arglist out;
    arglist inout;
} args;

typedef struct iter {
    char* sym;
    expr* start;
    expr* stop;
} iter;

typedef struct iterlist {
    iter iterations[MAX_ITER];
    int nb;
} iterlist;

typedef struct exprlist {
    expr* exprs[MAX_DIM];
    int nb;
} exprlist;

void add_to_arglist(arglist* arglist, expr* expr);
void arglist_copy(const arglist* src, arglist* dst);
void add_to_iterlist(iterlist* iterlist, iter* iter);
void add_to_dimlist(dimlist* dimlist, expr* expr);
void add_to_exprlist(exprlist* exprlist, expr* expr);

char* args_type_to_string(args_type type);
char* var_type_to_string(var_type type);
char* op_type_to_string(op_type type);
char* string_value_of_expr(const expr* expr);
char* cmp_type_to_string(cmp_type cmp);

float float_value_of_expr(const expr* expr);
int int_value_of_expr(const expr* expr);
void free_expr(expr* expr);

cmp_type inverse_cmp_type(const cmp_type cmp);

#endif // TYPES_H