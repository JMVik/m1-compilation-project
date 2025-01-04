#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "operations.h"
#include "../error_logger.h"
#include "../mips.h"

static void handle_assignment_into_var_i(const sym* dest, expr* expr_value);
static void handle_assignment_into_var_f(const sym* dest, expr* expr_value);
static void handle_simple_assignment_i(const char* reg, const expr* expr_value);
static void handle_simple_assignment_f(const char* reg, const expr* expr_value);
static void handle_complex_assignment_i(const char* reg, const expr* expr_value, int depth, int reg_offset);
static void handle_complex_assignment_f(const char* reg, const expr* expr_value, int depth, int reg_offset);
static bool types_can_match(var_type type1, var_type type2);

/**
 * Get a new expression with the value of a symbol.
 *
 * WARNING: this method allocates memory for the expression.
 * @param id the name of the symbol.
 * @return a new expression with the value of the symbol.
 */
expr* get_symbol_expr(const char* id) {
    // TODO : On arrive ici avec Fact.corec quand il essaye d'évaluer la fonction Output() dans la fonction Fact()
    //        Il faudrait traiter différement si l'expression est une fonction
    const sym* symbol = symtab_get_sym(id);
    expr* new_expr = malloc(sizeof(expr));
    new_expr->computable = false;
    new_expr->value_updated = false;
    new_expr->has_sub_expr = false;
    if (symbol != NULL && symbol->type == VT_FUNC) {
        if (symbol->sym_info.sym_func.args.out.nb == 0) {
            new_expr->type = VT_FLOAT;
            new_expr->expr_info.value.sval = strdup(id);
        } else {
            if (verify_sym_not_null(symbol, id)) return NULL;
            new_expr->type = symbol->sym_info.sym_func.args.out.types[0];
            new_expr->expr_info.value.sval = strdup(symbol->sym_info.sym_func.args.out.sym[0]);
        }
    } else {
        if (verify_sym_not_null(symbol, id)) return NULL;
        new_expr->type = symbol->type;
        new_expr->expr_info.value.sval = strdup(symbol->sym);
    }
    return new_expr;
}

/**
 * Get a new expression with an int value.
 *
 * WARNING: this method allocates memory for the expression.
 * @param value the int value.
 * @return a new expression with the int value.
 */
expr *get_new_int_expr(const int value) {
    expr *new_expr = malloc(sizeof(expr));
    new_expr->type = VT_INT;
    new_expr->has_sub_expr = false;
    new_expr->expr_info.value.ival = value;
    new_expr->computable = true;
    new_expr->value_updated = false;
    return new_expr;
}

/**
 * Get a new expression with a float value.
 *
 * WARNING: this method allocates memory for the expression.
 * @param value the float value.
 * @return a new expression with the float value.
 */
expr *get_new_float_expr(const float value) {
    expr *new_expr = malloc(sizeof(expr));
    new_expr->type = VT_FLOAT;
    new_expr->expr_info.value.fval = value;
    new_expr->has_sub_expr = false;
    new_expr->computable = true;
    new_expr->value_updated = false;
    return new_expr;
}

/**
 * Get a new expression with a string value.
 *
 * WARNING: this method allocates memory for the expression.
 * @param value the string value.
 * @return a new expression with the string value.
 */
expr *get_new_string_expr(const char *value) {
    expr *new_expr = malloc(sizeof(expr));
    new_expr->type = VT_INT;
    new_expr->expr_info.value.sval = strdup(value);
    new_expr->computable = false;
    new_expr->value_updated = false;
    new_expr->has_sub_expr = false;
    return new_expr;
}

/**
 * Compute an operation i.e. calculates the result of expr1 op expr2. If the 
 * expression it precomputes the result and return a new expression with the result.
 * If the expression is not computable, it will return a new expression with the sub expressions.
 * 
 * WARNING: this method frees expr1 & expr2 if the result is computable 
 * and allocates memory for the result.
 * @param expr1 the first expression to compute.
 * @param op the type of operator supported.
 * @param expr2 the second expression to compute.
 * @return a new expression which is the result of the compute operation.
 */
expr* compute_operation(expr* expr1, const op_type op, expr* expr2) {
    expr* result = malloc(sizeof(expr));
    if (result == NULL) {
        error_logger_add(ERR_MALLOC_FAILED);
        return NULL;
    }

    if (!types_can_match(expr1->type, expr2->type)) {
        error_logger_add(ERR_TYPE_COMPATIBILITY, var_type_to_string(expr1->type), var_type_to_string(expr2->type));
        return NULL;
    }
    
    result->computable = expr1->computable && expr2->computable;
    result->value_updated = false;
    result->type = expr1->type == VT_FLOAT || expr2->type == VT_FLOAT ? VT_FLOAT : VT_INT;
    result->has_sub_expr = false;
    if (result->computable) {
        compute_binary_operation(expr1, op, expr2, result);
        return result;
    } 

    // Here the result expression is not computable, so it's a composition of expr
    result->expr_info.sub_expr.expr1 = expr1;
    result->expr_info.sub_expr.expr2 = expr2;
    result->expr_info.sub_expr.op = op;
    result->has_sub_expr = true;

    return result;
}

/**
 * Compute the unary minus of an expression. Ex: -expr1.
 * If the expression is computable, it will return a new expression with the result.
 * If the expression is not computable, it will return a new expression with the sub expressions to 
 * simulate the multiplication by -1.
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
    result->computable = expr1->computable;
    result->value_updated = false;

    if (result->computable) {
        switch (expr1->type) {
        case VT_INT:
            result->expr_info.value.ival = -expr1->expr_info.value.ival;
            break;
        case VT_FLOAT:
            result->expr_info.value.fval = -expr1->expr_info.value.fval;
            break;
        }
        free(expr1);
        return result;
    }

    // Here we create an artificial expr to do * -1
    expr* expr2 = malloc(sizeof(expr));
    expr2->type = expr1->type;
    expr2->computable = true;
    expr2->value_updated = false;
    if (expr2->type == VT_FLOAT) {
        expr2->expr_info.value.fval = -1.0f;
    } else {
        expr2->expr_info.value.ival = 1;
    }
    result->has_sub_expr = true;
    result->expr_info.sub_expr.expr1 = expr1;
    result->expr_info.sub_expr.expr2 = expr2;
    result->expr_info.sub_expr.op = OP_MULT;
    return result;
}

/**
 * Compute a binary operation i.e. calculates the result of expr1 op expr2. If we are here
 * it means that the result is computable, so it will really compute the result.
 * 
 * WARNING: this method frees expr1 & expr2.
 * @param expr1 the first expression to compute.
 * @param op the type of operator supported.
 * @param expr2 the second expression to compute.
 * @param result the result of the operation.
 */
void compute_binary_operation(expr* expr1, const op_type op, expr* expr2, expr* result) {
    switch (op) {
    case OP_PLUS:
        if (result->type == VT_FLOAT) {
            result->expr_info.value.fval = float_value_of_expr(expr1) + float_value_of_expr(expr2);
        } else {
            result->expr_info.value.ival = int_value_of_expr(expr1) + int_value_of_expr(expr2);
        }
        break;
    case OP_MINUS:
        if (result->type == VT_FLOAT) {
            result->expr_info.value.fval = float_value_of_expr(expr1) - float_value_of_expr(expr2);
        } else {
            result->expr_info.value.ival = int_value_of_expr(expr1) - int_value_of_expr(expr2);
        }
        break;
    case OP_MULT:
        if (result->type == VT_FLOAT) {
            result->expr_info.value.fval = float_value_of_expr(expr1) * float_value_of_expr(expr2);
        } else {
            result->expr_info.value.ival = int_value_of_expr(expr1) * int_value_of_expr(expr2);
        }
        break;
    case OP_DIV:
        if (result->type == VT_FLOAT) {
            if (float_value_of_expr(expr2) == 0.0f) {
                error_logger_add(ERR_DIV_BY_ZERO);
                return;
            }
            result->expr_info.value.fval = float_value_of_expr(expr1) / float_value_of_expr(expr2);
        } else {
            if (int_value_of_expr(expr2) == 0) {
                error_logger_add(ERR_DIV_BY_ZERO);
                return;
            }
            result->expr_info.value.ival = int_value_of_expr(expr1) / int_value_of_expr(expr2);
        }
        break;
    case OP_MOD:
        if (result->type == VT_FLOAT) {
            error_logger_add(ERR_MOD_ON_FLOAT);
            return;
        }
        if (int_value_of_expr(expr2) == 0) {
            error_logger_add(ERR_DIV_BY_ZERO);
            return;
        }
        result->expr_info.value.ival = int_value_of_expr(expr1) % int_value_of_expr(expr2);
        break;
    default:
        error_logger_add(ERR_INVALID_OPERATOR, op_type_to_string(op));
        return;
    }
    free(expr1);
    free(expr2);
}

/**
 * This method will force the computation of all sub expressions and will free all expressions inside expr1.
 * If there is a variable in the expression, it will be replaced by its value.
 * 
 * WARNING: this method frees all expression inside expr1.
 * @param expr1 the expression to force the computation.
 */
void force_compute_operation(expr* expr1) {
    if (expr1->has_sub_expr) {
        force_compute_operation(expr1->expr_info.sub_expr.expr1);
        force_compute_operation(expr1->expr_info.sub_expr.expr2);
        compute_binary_operation(expr1->expr_info.sub_expr.expr1, expr1->expr_info.sub_expr.op, expr1->expr_info.sub_expr.expr2, expr1);
        expr1->has_sub_expr = false;
        expr1->computable = true;
    } else {
        if (expr1->computable) {
            return;
        }
        expr1->computable = true;
        const sym* symbol = symtab_get_sym(expr1->expr_info.value.sval);
        if (expr1->type == VT_INT) {
            expr1->expr_info.value.ival = symbol->sym_info.sym_var.value.ival;
        } else {
            expr1->expr_info.value.fval = symbol->sym_info.sym_var.value.fval;
        }
    }
}

/**
 * Handle an operation i.e. generates the MIPS code for the operation "id = id op expr_value".
 *
 * WARNING: this method frees expr_value.
 * @param id the name of the symbol.
 * @param op the type of operator supported.
 * @param expr_value the value of the operation.
 */
void handle_operation(const char* id, const op_type op, expr* expr_value) {
#if DEBUG
    fprintf(stderr, "  Handle operation : \"%s %s\" \n", id, op_type_to_string(op));
#endif
    if (expr_value == NULL) {
        error_logger_add(ERR_NO_VALUE, id);
        return;
    }
#if DEBUG
    char* expr_string = string_value_of_expr(expr_value);
    fprintf(stderr, "  Expression is : %s\n", expr_string);
    free(expr_string);
#endif

    const sym* sym_dest = symtab_get_sym(id);
    if (verify_sym_not_null(sym_dest, id)) return;
    if (op == OP_EQUAL) {
        handle_assignment_into_var(sym_dest, expr_value);
        return;
    }

    expr* dest = get_symbol_expr(id);
    expr* result = compute_operation(dest, op, expr_value);
    handle_assignment_into_var(sym_dest, result);
}

/**
 * Handle an assignment i.e. generates the MIPS code for the assignment.
 * It will generate the MIPS code for the operation "dest = eval expr_value".
 * It will check the type of the destination symbol and will call the appropriate method.
 *
 * WARNING: this method frees expr_value.
 * @param dest the destination symbol.
 * @param expr_value the value to assign to the destination symbol.
 */
void handle_assignment_into_var(const sym* dest, expr* expr_value) {
    if (dest->type == VT_INT) {
        handle_assignment_into_var_i(dest, expr_value);
    } else {
        handle_assignment_into_var_f(dest, expr_value);
    }
}

/**
 * Handle an assignment for an INTEGER i.e. generates the MIPS code for the assignment.
 * It will generate the MIPS code for the operation "reg = eval expr_value".
 *
 * @param reg the destination register.
 * @param expr_value the value to assign to the destination register.
 */
void handle_assignment_into_reg_i(const char* reg, const expr* expr_value) {
#if DEBUG
    fprintf(stderr, "    Handle assignment into reg '%s'\n", reg);
#endif
    if (expr_value->computable) {
        handle_simple_assignment_i(reg, expr_value);
    } else {
        handle_complex_assignment_i(reg, expr_value, 0, 0);
    }
}

/**
 * Handle an assignment for a FLOAT i.e. generates the MIPS code for the assignment.
 * It will generate the MIPS code for the operation "reg = eval expr_value".
 *
 * WARNING: this method frees expr_value.
 * @param reg the destination register.
 * @param expr_value the value to assign to the destination register.
 */
void handle_assignment_into_reg_f(const char* reg, expr* expr_value) {
#if DEBUG
    fprintf(stderr, "    Handle assignment into reg '%s'\n", reg);
#endif
    if (expr_value->computable) {
        handle_simple_assignment_f(reg, expr_value);
    } else {
        handle_complex_assignment_f(reg, expr_value, 0, 0);
    }
}

/**
 * Handle an array operation i.e. generates the MIPS code for the operation.
 * It will generate the MIPS code for the operation "array[exprlist] = array[exprlist] op expr_value".
 * An exprlist represent all the expressions inside the brackets.
 * For example : array[E1,E2,E3] = array[E1,E2,E3] op expr_value.
 *
 * Warning: this method will reset the number of expression in the exprlist.
 * @param id the name of the symbol.
 * @param op the type of operator supported.
 * @param exprlist the list of expressions to access the array.
 * @param expr_value the value of the operation.
 */
void handle_array_operation(const char* id, const op_type op, exprlist* exprlist, expr* expr_value) {
#if DEBUG
    fprintf(stderr, "  Handle array operation : \"%s %s\" \n", id, op_type_to_string(op));
#endif
    const sym* symbol = symtab_get_sym(id);
    if (verify_sym_not_null(symbol, id)) return;
    for (int i=0; i<exprlist->nb; i++) {
        if (exprlist->exprs[i]->type != VT_INT) {
            error_logger_add(ERR_ARRAY_INDEX_TYPE_NOT_ALLOWED, id, var_type_to_string(exprlist->exprs[i]->type));
            exprlist->nb = 0;
            return;
        }
    }
    if (expr_value->type != VT_FLOAT) {
        error_logger_add(ERR_ARRAY_VALUE_TYPE_NOT_ALLOWED, id, var_type_to_string(expr_value->type));
        exprlist->nb = 0;
        return;
    }
    compute_addr_offset_into_reg("$t8", symbol, exprlist);
    mips_load_addr_in_reg_f("$t8", "$f1");
    handle_assignment_into_reg_f("$f0", expr_value);
    switch(op) {
        case OP_EQUAL:
            break;
        case OP_PLUS:
            mips_add_operation_f("$f0", "$f1", "$f0", OP_PLUS);
            break;
        case OP_MINUS:
            mips_add_operation_f("$f0", "$f1", "$f0", OP_MINUS);
            break;
        case OP_MULT:
            mips_add_operation_f("$f0", "$f1", "$f0", OP_MULT);
            break;
        case OP_DIV:
            mips_add_operation_f("$f0", "$f1", "$f0", OP_DIV);
            break;
        case OP_MOD:
            error_logger_add(ERR_MOD_ON_FLOAT);
            exprlist->nb = 0;
            return;
        default:
            error_logger_add(ERR_INVALID_OPERATOR, op_type_to_string(op));
            exprlist->nb = 0;
            return;
    }
    mips_save_reg_to_addr_f("$t8", "$f0");
    exprlist->nb = 0;
}

/**
 * Compute the address for an array based on the expression list. The result will be the address of the array + the offset.
 * For example a 3D array will be computed as : array + (E1 * DIM2 * DIM3) + (E2 * DIM3) + E3.
 *
 * WARNING: this method frees all expression inside exprlist.
 * @param reg_addr the destination register.
 * @param symbol the symbol to compute the address.
 * @param exprlist the list of expressions to compute the offset.
 */
void compute_addr_offset_into_reg(const char* reg_addr, const sym* symbol, const exprlist* exprlist) {
    char reg_tmp1[16] = {0};
    char reg_tmp2[16] = {0};
    mips_load_sym_addr_in_reg(reg_addr, symbol);
    for (int i = 0; i < exprlist->nb; i++) {
        expr* expr = exprlist->exprs[i];
        snprintf(reg_tmp1, sizeof(reg_tmp1), "$s%d", i % 8);
        handle_assignment_into_reg_i(reg_tmp1, expr);

        // Here we compute the offset for the current expression (Ei) i.e. Ei * Dim(i+1) * Dim(i+2) ... 
        snprintf(reg_tmp2, sizeof(reg_tmp2), "$s%d", (i + 1) % 8);
        for (int j = 1; j < symbol->sym_info.sym_array.nb_dim - 1 - i; j++) {
            handle_assignment_into_reg_i(reg_tmp2, symbol->sym_info.sym_array.size_dim[j]); // tmp2 = Dim(j)
            mips_add_operation_i(reg_tmp1, reg_tmp1, reg_tmp2, OP_MULT); // tmp1 *= tmp2 
            mips_assign_reg_i(reg_tmp2, 4); // 4 bytes for each element
            mips_add_operation_i(reg_tmp1, reg_tmp1, reg_tmp2, OP_MULT); // tmp1 *= 4
            mips_add_operation_i(reg_addr, reg_addr, reg_tmp1, OP_PLUS); // reg_addr += tmp1
        }

        // For the last expression there is no multiplication by the next dimension
        if (i == exprlist->nb - 1) {
            mips_assign_reg_i(reg_tmp2, 4); // 4 bytes for each element
            mips_add_operation_i(reg_tmp1, reg_tmp1, reg_tmp2, OP_MULT); // tmp1 *= 4
            mips_add_operation_i(reg_addr, reg_addr, reg_tmp1, OP_PLUS); // reg_addr += tmp1
        }
        free_expr(expr);
    }
}

/**
 * Check if the expression has only variables which are declared with a value.
 *
 * @param expr_value the expression to check.
 * @return true if the expression has only variables which are declared with a value, false otherwise.
 */
bool expr_has_only_var_which_are_declared_with_value(const expr* expr_value) {
    if (expr_value->computable) { // ERREUR ICI -> expr_value est NULL
        return true;
    }
    if (expr_value->has_sub_expr) {
        return expr_has_only_var_which_are_declared_with_value(expr_value->expr_info.sub_expr.expr1) &&
            expr_has_only_var_which_are_declared_with_value(expr_value->expr_info.sub_expr.expr2);
    }
    const sym* symbol = symtab_get_sym(expr_value->expr_info.value.sval);
    return symbol != NULL && symbol->type == VT_INT && symbol->sym_info.sym_var.declared_with_value;
}

/**
 * Handle a simple assignment for an INTEGER i.e. generates the MIPS code for the assignment.
 * It will generate the MIPS code for the operation "reg = eval expr_value". The expression 
 * must be computable.
 *
 * @param reg the destination register.
 * @param expr_value the value to assign to the destination register.
 */
static void handle_simple_assignment_i(const char* reg, const expr* expr_value) {
    if (expr_value->type != VT_FLOAT && expr_value->type != VT_INT) {
        error_logger_add(ERR_SYM_TYPE_NOT_EXIST, var_type_to_string(expr_value->type), reg);
        return;
    }
    mips_assign_reg_i(reg, int_value_of_expr(expr_value));
}

/**
 * Handle a simple assignment for a FLOAT i.e. generates the MIPS code for the assignment.
 * It will generate the MIPS code for the operation "reg = eval expr_value". The expression
 * must be computable.
 *
 * @param reg the destination register.
 * @param expr_value the value to assign to the destination register.
 */
static void handle_simple_assignment_f(const char* reg, const expr* expr_value) {
    if (expr_value->type != VT_FLOAT && expr_value->type != VT_INT) {
        error_logger_add(ERR_SYM_TYPE_NOT_EXIST, var_type_to_string(expr_value->type), reg);
        return;
    }
    mips_assign_reg_f(reg, float_value_of_expr(expr_value));
}

/**
 * Handle a complex assignment for an INTEGER i.e. generates the MIPS code for the assignment.
 * It will generate the MIPS code for the operation "reg = eval expr_value". The expression
 * can be complex and will be evaluated recursively.
 *
 * @param reg the destination register.
 * @param expr_value the value to assign to the destination register.
 * @param depth the depth of the recursion.
 * @param reg_offset the offset of the register to use.
 */
static void handle_complex_assignment_i(const char* reg, const expr* expr_value, const int depth, const int reg_offset) {
    char current_reg[16] = {0};
    char left_result[16] = {0};
    char right_result[16] = {0};
    snprintf(current_reg, sizeof(current_reg), "$t%d", reg_offset % 8);
    snprintf(left_result, sizeof(left_result), "$t%d", (reg_offset + 1) % 8);
    snprintf(right_result, sizeof(right_result), "$t%d", (reg_offset + 2) % 8);

    if (expr_value->has_sub_expr) {
        handle_complex_assignment_i(reg, expr_value->expr_info.sub_expr.expr1, depth + 1, (reg_offset + 1) % 8);
        handle_complex_assignment_i(reg, expr_value->expr_info.sub_expr.expr2, depth + 1, (reg_offset + 2) % 8);
        mips_add_operation_i(current_reg, left_result, right_result, expr_value->expr_info.sub_expr.op);
        if (depth == 0) {
            mips_move_i(reg, current_reg);
        }
        return;
    }

    if (expr_value->computable) {
        switch (expr_value->type) {
        case VT_INT:
            mips_assign_reg_i(current_reg, expr_value->expr_info.value.ival);
            break;
        case VT_FLOAT:
            mips_assign_reg_i(current_reg, int_value_of_expr(expr_value));
            break;
        default:
            error_logger_add(ERR_EXPR_TYPE_NOT_MANAGED, var_type_to_string(expr_value->type));
            break;
        }
    } else {
        if (expr_value->type == VT_FLOAT) {
            char float_reg[16] = {0};
            snprintf(float_reg, sizeof(float_reg), "$f%d", reg_offset % 8);
            mips_load_from_var_f(float_reg, expr_value->expr_info.value.sval);
            mips_convert_float_to_int(float_reg, "$t8");
            mips_move_i(current_reg, "$t8");
        } else {
            mips_load_from_var_i(current_reg, expr_value->expr_info.value.sval);
        }

        if (depth == 0) {
            mips_move_i(reg, current_reg);
        }
    }
}

/**
 * Handle a complex assignment for a FLOAT i.e. generates the MIPS code for the assignment.
 * It will generate the MIPS code for the operation "reg = eval expr_value". The expression
 * can be complex and will be evaluated recursively.
 *
 * @param reg the destination register.
 * @param expr_value the value to assign to the destination register.
 * @param depth the depth of the recursion.
 * @param reg_offset the offset of the register to use.
 */
static void handle_complex_assignment_f(const char* reg, const expr* expr_value, const int depth, const int reg_offset) {
    char current_reg[16] = {0};
    char left_result[16] = {0};
    char right_result[16] = {0};
    snprintf(current_reg, sizeof(current_reg), "$f%d", reg_offset % 8);
    snprintf(left_result, sizeof(left_result), "$f%d", (reg_offset + 1) % 8);
    snprintf(right_result, sizeof(right_result), "$f%d", (reg_offset + 2) % 8);

    if (expr_value->has_sub_expr) {
        handle_complex_assignment_f(reg, expr_value->expr_info.sub_expr.expr1, depth + 1, (reg_offset + 1) % 8);
        handle_complex_assignment_f(reg, expr_value->expr_info.sub_expr.expr2, depth + 1, (reg_offset + 2) % 8);
        mips_add_operation_f(current_reg, left_result, right_result, expr_value->expr_info.sub_expr.op);
        if (depth == 0) {
            mips_move_f(reg, current_reg);
        }
        return;
    }

    if (expr_value->computable) {
        switch (expr_value->type) {
        case VT_INT:
            mips_assign_reg_f(current_reg, float_value_of_expr(expr_value));
            break;
        case VT_FLOAT:
            mips_assign_reg_f(current_reg, expr_value->expr_info.value.fval);
            break;
        default:
            error_logger_add(ERR_EXPR_TYPE_NOT_MANAGED, var_type_to_string(expr_value->type));
            break;
        }
    } else {
        if (expr_value->type == VT_FLOAT) {
            mips_load_from_var_f(current_reg, expr_value->expr_info.value.sval);
        } else {
            char int_reg[16] = {0};
            snprintf(int_reg, sizeof(int_reg), "$t%d", reg_offset % 8);
            mips_load_from_var_i(int_reg, expr_value->expr_info.value.sval);
            mips_convert_int_to_float(int_reg, "$f8");
            mips_move_f(current_reg, "$f8");
        }
        if (depth == 0) {
            mips_move_f(reg, current_reg);
        }
    }
}

/**
 * Check if two types can match. They only match if they are the same or if one is an int and the other a float.
 * @param type1 the first type.
 * @param type2 the second type.
 * @return true if the types can match, false otherwise.
 */
static bool types_can_match(const var_type type1, const var_type type2) {
    return type1 == type2 || (type1 == VT_INT && type2 == VT_FLOAT) || (type1 == VT_FLOAT && type2 == VT_INT);
}

/**
 * Handle an assignment for an INTEGER i.e.
 * If the expression is computable, it will assign the value to the variable.
 * If the expression is not computable, it will call the appropriate method.
 * 
 * WARNING: this method frees expr_value.
 * @param dest the destination symbol.
 * @param expr_value the value to assign to the destination symbol.
 */
static void handle_assignment_into_var_i(const sym* dest, expr* expr_value) {
    if (expr_value->computable) {
        mips_assign_var_i(dest, int_value_of_expr(expr_value));
    } else {
        const char* reg = "$a0";
        handle_complex_assignment_i(reg, expr_value, 0, 0);
        mips_save_reg_to_var_i(reg, dest->sym);
    }

    // If the variable is used for the declaration of the dimension of an array, we need to update the size of the array
    for (int i = 0; i < MAX_SYM; i++) {
        const sym* symbol = &st->tab[i];
        if (symbol->type == VT_ARRAY && !symbol->sym_info.sym_array.known_size) {
            bool all_expr_dim_value_updated = true;
            for (int j = 0; j < symbol->sym_info.sym_array.nb_dim; j++) {
                expr* expr_dim = symbol->sym_info.sym_array.size_dim[j];
                if (!expr_dim->has_sub_expr && !expr_dim->computable && expr_dim->type == VT_INT && strcmp(expr_dim->expr_info.value.sval, dest->sym) == 0) {
                    expr_dim->value_updated = true;
                }
                all_expr_dim_value_updated &= expr_dim->value_updated;
            }

            // All the expressions have been updated, we can generate the mips to alloc the array
            if (all_expr_dim_value_updated) {
                mips_assign_reg_i("$a0", 4); // Will contains the size of the array
                for (int j = 0; j < symbol->sym_info.sym_array.nb_dim; j++) {
                    const expr* expr_dim = symbol->sym_info.sym_array.size_dim[j];
                    handle_assignment_into_reg_i("$t8", expr_dim); // $t8 contains the evaluation of the expression
                    mips_add_operation_i("$a0", "$a0", "$t8", OP_MULT); // $a0 *= $t8
                }
                mips_alloc_array(symbol->sym, "$a0");
            }
        }
    }
    free_expr(expr_value);
}

/**
 * Handle an assignment for a FLOAT i.e.
 * If the expression is computable, it will assign the value to the variable.
 * If the expression is not computable, it will call the appropriate method.
 * 
 * WARNING: this method frees expr_value.
 * @param dest the destination symbol.
 * @param expr_value the value to assign to the destination symbol.
 */
static void handle_assignment_into_var_f(const sym* dest, expr* expr_value) {
    if (expr_value->computable) {
        mips_assign_var_f(dest, float_value_of_expr(expr_value));
    } else {
        const char* reg = "$f0";
        handle_complex_assignment_f(reg, expr_value, 0, 0);
        mips_save_reg_to_var_f(reg, dest->sym);
    }
    free_expr(expr_value);
}