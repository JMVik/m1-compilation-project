#include "types.h"

#include <stdio.h>
#include <stdlib.h>

char* args_type_to_string(const args_type type) {
    switch (type) {
        case ARGS_IN: return "in";
        case ARGS_OUT: return "out";
        case ARGS_INOUT: return "inout";
        default : return "Unknown args_type";
    }
}

char* var_type_to_string(const var_type type) {
    switch (type) {
        case VT_INT: return "int";
        case VT_FLOAT: return "float";
        case VT_FUNC: return "func";
        default : return "Unknown var_type";
    }
}

char *op_type_to_string(const op_type type) {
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
        return (float)expr->expr_info.value.ival;
    }
    return expr->expr_info.value.fval;
}

int int_value_of_expr(const expr *expr) {
    if (expr->type == VT_FLOAT) {
        return (int)expr->expr_info.value.fval;
    }
    return expr->expr_info.value.ival;
}

char* string_value_of_expr(const expr* expr) {
    char* buffer = calloc(256, sizeof(char));
    if (expr->computable) {
        switch (expr->type) {
            case VT_INT:
                snprintf(buffer, 256, "%d", expr->expr_info.value.ival);
                break;
            case VT_FLOAT:
                snprintf(buffer, 256, "%f", expr->expr_info.value.fval);
                break;
        }
        return buffer;
    }
    char *tmp1, *tmp2;
    switch (expr->type) {
        case VT_INT:
            if (expr->has_sub_expr) {
                tmp1 = string_value_of_expr(expr->expr_info.sub_expr.expr1);
                tmp2 = string_value_of_expr(expr->expr_info.sub_expr.expr2);
                snprintf(buffer, 256, "(%s %s %s)", tmp1, op_type_to_string(expr->expr_info.sub_expr.op), tmp2);
                free(tmp1);
                free(tmp2);
            }  else {
                snprintf(buffer, 256, "(%s)", expr->expr_info.value.sval);
            }
            break;
        case VT_FLOAT:
            if (expr->has_sub_expr) {
                tmp1 = string_value_of_expr(expr->expr_info.sub_expr.expr1);
                tmp2 = string_value_of_expr(expr->expr_info.sub_expr.expr2);
                snprintf(buffer, 256, "(%s %s %s)", tmp1, op_type_to_string(expr->expr_info.sub_expr.op), tmp2);
                free(tmp1);
                free(tmp2);
            }  else {
                snprintf(buffer, 256, "(%s)", expr->expr_info.value.sval);
            }
            break;
    }
    return buffer;
}

void free_expr(expr* expr) {
    if (expr == NULL) {
        return;
    }
    if (expr->has_sub_expr) {
        free_expr(expr->expr_info.sub_expr.expr1);
        free_expr(expr->expr_info.sub_expr.expr2);
    }
    free(expr);
}