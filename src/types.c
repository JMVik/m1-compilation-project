#include "types.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "error_logger.h"

/**
 * Add an expression to an argument list.
 *
 * WARNING: this method frees expr.
 * @param arglist the argument list.
 * @param expr the expression to add.
 */
void add_to_arglist(arglist* arglist, expr* expr) {
    arglist->sym[arglist->nb] = expr->expr_info.value.sval;
    arglist->types[arglist->nb++] = expr->type;
    free(expr);
}

/**
 * Copy an argument list from src to dst.
 *
 * WARNING: this method allocates memory for the strings in the destination argument list.
 * @param src the source argument list.
 * @param dst the destination argument list.
 */
void arglist_copy(const arglist* src, arglist* dst) {
    dst->nb = src->nb;
    for (int i = 0; i < src->nb; i++) {
        dst->sym[i] = strdup(src->sym[i]);
        dst->types[i] = src->types[i];
    }
}

/**
 * Add an iteration to an iteration list.
 *
 * WARNING: this method free iter.
 * @param iterlist the iteration list.
 * @param iter the iteration to add.
 */
void add_to_iterlist(iterlist* iterlist, iter* iter) {
    iterlist->iterations[iterlist->nb].sym = iter->sym;
    iterlist->iterations[iterlist->nb].start = iter->start;
    iterlist->iterations[iterlist->nb++].stop = iter->stop;
    free(iter);
}

/**
 * Add a dimension to a dimension list.
 *
 * @param dimlist the dimension list.
 * @param expr the expression to add.
 */
void add_to_dimlist(dimlist* dimlist, expr* expr) {
    dimlist->dim[dimlist->nb++] = expr;
}

/**
 * Add an expression to an expression list.
 *
 * @param exprlist the expression list.
 * @param expr the expression to add.
 */
void add_to_exprlist(exprlist* exprlist, expr* expr) {
    exprlist->exprs[exprlist->nb++] = expr;
}

/**
 * Give a string representation of the args_type.
 * 
 * @param type The args_type to convert
 * @return The string representation of the args_type
 */
char* args_type_to_string(const args_type type) {
    switch (type) {
        case ARGS_IN: return "in";
        case ARGS_OUT: return "out";
        case ARGS_INOUT: return "inout";
        default : return "Unknown args_type";
    }
}

/**
 * Give a string representation of the var_type.
 * 
 * @param type The var_type to convert
 * @return The string representation of the var_type
 */
char* var_type_to_string(const var_type type) {
    switch (type) {
        case VT_INT: return "int";
        case VT_FLOAT: return "float";
        case VT_FUNC: return "func";
        case VT_ARRAY: return "array";
        default : return "Unknown var_type";
    }
}

/**
 * Give a string representation of the op_type.
 * 
 * @param type The op_type to convert
 * @return The string representation of the op_type
 */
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

/**
 * Get the float value of an expression, if the expression is an integer, it will be cast to a float.
 * 
 * @param expr The expression to get the value from
 * @return The float value of the expression
 */
float float_value_of_expr(const expr *expr) {
    if (expr->type == VT_INT) {
        return (float)expr->expr_info.value.ival;
    }
    return expr->expr_info.value.fval;
}

/**
 * Get the integer value of an expression, if the expression is a float, it will be cast to an integer.
 * 
 * @param expr The expression to get the value from
 * @return The integer value of the expression
 */
int int_value_of_expr(const expr *expr) {
    if (expr->type == VT_FLOAT) {
        return (int)expr->expr_info.value.fval;
    }
    return expr->expr_info.value.ival;
}

/**
 * Get the string representation of an expression.
 * 
 * @param expr The expression to get the value from
 * @return The string value of the expression
 */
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
    if (expr->has_sub_expr) {
        char* tmp1 = string_value_of_expr(expr->expr_info.sub_expr.expr1);
        char* tmp2 = string_value_of_expr(expr->expr_info.sub_expr.expr2);
        snprintf(buffer, 256, "(%s %s %s)", tmp1, op_type_to_string(expr->expr_info.sub_expr.op), tmp2);
        free(tmp1);
        free(tmp2);
    } else {
        snprintf(buffer, 256, "(%s)", expr->expr_info.value.sval);
    }
    return buffer;
}

char* cmp_type_to_string(const cmp_type cmp) {
    switch (cmp) {
        case CMP_EQUAL: return "==";
        case CMP_NOT_EQUAL: return "!=";
        case CMP_LESS: return "<";
        case CMP_LESS_EQUAL: return "<=";
        case CMP_GREATER: return ">";
        case CMP_GREATER_EQUAL: return ">=";
        default: return "Unknown cmp_type";
    }
}

/**
 * Free an expression, if the expression has sub expressions, they will be freed too.
 * 
 * @param expr The expression to free
 */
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

cmp_type inverse_cmp_type(const cmp_type cmp) {
    switch (cmp) {
    case CMP_EQUAL:
        return CMP_NOT_EQUAL;
    case CMP_NOT_EQUAL:
        return CMP_EQUAL;
    case CMP_LESS:
        return CMP_GREATER_EQUAL;
    case CMP_LESS_EQUAL:
        return CMP_GREATER;
    case CMP_GREATER:
        return CMP_LESS_EQUAL;
    case CMP_GREATER_EQUAL:
        return CMP_LESS;
    }
    return CMP_EQUAL;
}
