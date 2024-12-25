#ifndef TYPES_H
#define TYPES_H

typedef enum var_type { 
    VT_INT, 
    VT_FLOAT, 
    VT_VAR, 
    VT_FUNC 
} var_type;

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
} expr;

char* args_type_to_string(args_type type);

#endif // TYPES_H