#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "operations.h"
#include "../error_logger.h"
#include "../mips.h"

static bool __types_can_match(var_type type1, var_type type2);

/**
 * Get a new expression with the value of a symbol.
 * @param id the name of the symbol.
 * @return a new expression with the value of the symbol.
 */
expr* get_symbol_expr(const char* id) {
    sym* symbol = symtab_get_sym(id);
    if (symbol == NULL) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return NULL;
    } else {
        expr* expr = malloc(sizeof(expr));
        expr->type = symbol->type;
        expr->value.sval = symbol->sym;
        return expr;
    }
}

/**
 * Handle an operation i.e. generates the MIPS code for the operation.
 * 
 * WARNING: this method frees expr_value.
 * @param id the name of the symbol.
 * @param op the type of operator supported.
 * @param expr_value the value of the operation.
 */
void handle_operation(const char* id, op_type op, expr* expr_value) {
#if DEBUG
    fprintf(stderr, "  Handle operation : \"%s %s\" \n", id, op_type_to_string(op));
#endif
    if (expr_value == NULL) {
        error_logger_add(ERR_NO_VALUE);
        return;
    }

    sym* sym_dest = symtab_get_sym(id);
    if (sym_dest == NULL) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }
    if (op == OP_EQUAL) {
        handle_assignment(sym_dest, expr_value);
        return;
    }

    expr* dest = get_symbol_expr(id);
    expr* result = compute_operation(dest, op, expr_value);
    handle_assignment(sym_dest, result);
}

/**
 * JM LE GROS TROLLEUR IL VOULAIT DIRECTEMENT FAIRE UNE OPTI.
 * TODO: si l'expression est simple et qu'elle a été calculée => assign_var
 * si l'expression dépend d'une variable => generer le mips qui permet de faire le calcul
 */

/**
 * Handle an assignment i.e. generates the MIPS code for the assignment.
 * 
 * WARNING: this method frees expr.
 * @param dest the destination symbol.
 * @param expr the value to assign to the destination symbol.
 */
void handle_assignment(sym* dest, expr* expr) {
#if DEBUG
    fprintf(stderr, "    Handle assignment for '%s'\n", dest->sym);
#endif
    switch (expr->type) {
        case VT_FLOAT:
            if (dest->type == VT_INT) {
                mips_assign_var_i(dest, int_value_of_expr(expr));
            } else {
                mips_assign_var_f(dest, float_value_of_expr(expr));
            }
            break;
        case VT_INT:
            if (dest->type == VT_FLOAT) {
                fprintf(stderr, "      expr is type %s & dest type is %s with value %.3f\n", var_type_to_string(expr->type), var_type_to_string(dest->type), float_value_of_expr(expr));
                mips_assign_var_f(dest, float_value_of_expr(expr));
            } else {
                fprintf(stderr, "      expr is type %s & dest type is %s with value %d\n", var_type_to_string(expr->type), var_type_to_string(dest->type), int_value_of_expr(expr));
                mips_assign_var_i(dest, int_value_of_expr(expr));
            }
            break;
        default:
            error_logger_add(ERR_SYM_TYPE_NOT_EXIST, var_type_to_string(expr->type), dest->sym);
            break;
    }
}

/**
 * Compute an operation i.e. calculates the result of expr1 op expr2.
 * 
 * WARNING: this method frees expr1 & expr2.
 * @param expr1 the first expression to compute.
 * @param op the type of operator supported.
 * @param expr2 the second expression to compute.
 * @return a new expression which is the result of the compute operation.
 */
expr* compute_operation(expr* expr1, op_type op, expr* expr2) {
    expr* result = malloc(sizeof(expr));
    if (result == NULL) {
        error_logger_add(ERR_MALLOC_FAILED);
        return NULL;
    }

    if (!__types_can_match(expr1->type, expr2->type)) {
        error_logger_add(ERR_TYPE_COMPATIBILITY, var_type_to_string(expr1->type), var_type_to_string(expr2->type));
        return NULL;
    }
    
    result->type = expr1->type == VT_FLOAT || expr2->type == VT_FLOAT ? VT_FLOAT : VT_INT;
    switch (op) {
        case OP_PLUS:
            if (result->type == VT_FLOAT) {
                result->value.fval = float_value_of_expr(expr1) + float_value_of_expr(expr2);
            } else {
                result->value.ival = int_value_of_expr(expr1) + int_value_of_expr(expr2);
            }
            break;
        case OP_MINUS:
            if (result->type == VT_FLOAT) {
                result->value.fval = float_value_of_expr(expr1) - float_value_of_expr(expr2);
            } else {
                result->value.ival = int_value_of_expr(expr1) - int_value_of_expr(expr2);
            }
            break;
        case OP_MULT:
            if (result->type == VT_FLOAT) {
                result->value.fval = float_value_of_expr(expr1) * float_value_of_expr(expr2);
            } else {
                result->value.ival = int_value_of_expr(expr1) * int_value_of_expr(expr2);
            }
            break;
        case OP_DIV:
            if (result->type == VT_FLOAT) {
                if (float_value_of_expr(expr2) == 0.0f) {
                    error_logger_add(ERR_DIV_BY_ZERO);
                    return NULL;
                }
                result->value.fval = float_value_of_expr(expr1) / float_value_of_expr(expr2);
            } else {
                if (int_value_of_expr(expr2) == 0) {
                    error_logger_add(ERR_DIV_BY_ZERO);
                    return NULL;
                }
                result->value.ival = int_value_of_expr(expr1) / int_value_of_expr(expr2);
            }
            break;
        case OP_MOD:
            if (result->type == VT_FLOAT) {
                error_logger_add(ERR_MOD_ON_FLOAT);
                return NULL;
            }
            if (int_value_of_expr(expr2) == 0) {
                error_logger_add(ERR_DIV_BY_ZERO);
                return NULL;
            }
            result->value.ival = int_value_of_expr(expr1) % int_value_of_expr(expr2);
            break;
        default:
            error_logger_add(ERR_INVALID_OPERATOR, op_type_to_string(op));
            return NULL;
    }

    free(expr1);
    free(expr2);
    return result;
}

/**
 * Compute the unary minus of an expression.
 * 
 * WARNING: this method frees expr1.
 * @param expr1 the expression to compute the unary minus.
 * @return a new expression which is the result of the unary minus.
 */
expr* compute_unary_minus(expr* expr1) {
    expr* result = malloc(sizeof(expr));
    if (result == NULL) {
        error_logger_add(ERR_MALLOC_FAILED);
        return NULL;
    }
    result->type = expr1->type;

    switch (expr1->type) {
        case VT_INT:
            result->value.ival = -expr1->value.ival;
            break;
        case VT_FLOAT:
            result->value.fval = -expr1->value.fval;
            break;
    }

    free(expr1);
    return result;
}

/**
 * Check if two types can match. They only match if they are the same or if one is an int and the other a float.
 * @param type1 the first type.
 * @param type2 the second type.
 * @return true if the types can match, false otherwise.
 */
static bool __types_can_match(var_type type1, var_type type2) {
    return type1 == type2 || (type1 == VT_INT && type2 == VT_FLOAT) || (type1 == VT_FLOAT && type2 == VT_INT);
}