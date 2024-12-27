#include "types.h"

#include <stdio.h>

char* args_type_to_string(args_type type) {
    switch (type) {
        case ARGS_IN: return "in";
        case ARGS_OUT: return "out";
        case ARGS_INOUT: return "inout";
        default : return "Unknown args_type";
    }
}

char* var_type_to_string(var_type type) {
    switch (type) {
        case VT_INT: return "int";
        case VT_FLOAT: return "float";
        case VT_FUNC: return "func";
        default : return "Unknown var_type";
    }
}

char *op_type_to_string(op_type type) {
    switch (type) {
        case OP_PLUS: return "+";
        case OP_MINUS: return "-";
        case OP_DIV: return "/";
        case OP_MULT: return "*";
        case OP_MOD: return "%";
        case OP_EQUAL: return "=";
        default : return "Unknown op_type";
    }
}

float float_value_of_expr(const expr *expr) {
    if (expr->type == VT_INT) {
        return (float)expr->value.ival;
    }
    return expr->value.fval;
}

int int_value_of_expr(const expr *expr) {
    if (expr->type == VT_FLOAT) {
        return (int)expr->value.fval;
    }
    return expr->value.ival;
}