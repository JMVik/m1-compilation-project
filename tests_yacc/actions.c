#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "actions.h"
#include "symtab.h"
#include "types.h"
#include "error_logger.h"

void add_sym_with_data(const char* id, enum type sym_type, const char* data_type, const char* value);

int str_counter = 1;

void declare_symbol(const char* id, enum type sym_type, const expr* value) {
    char buffer[64] = {0};
    if (value) {
        switch (sym_type) {
            case GVAR:
                char* valType = mips_get_data(value->value.sval, true);
                char* valValue = mips_get_data(value->value.sval, false);
                if (!valType || !valValue) {
                    error_logger_add(ERR_DATA_NOT_EXIST, value->value.sval);
                    return;
                }
                if (strcmp(valType, ".word") == 0) {
                    add_sym_with_data(id, SINT, ".word", valValue);
                } else if (strcmp(valType, ".float") == 0) {
                    add_sym_with_data(id, SFLOAT, ".float", valValue);
                } else {
                    error_logger_add(ERR_SYM_TYPE_NOT_EXIST, (char*)sym_type, id);
                }
                break;
            case GINT:
                snprintf(buffer, sizeof(buffer), "%d", value->value.ival);
                add_sym_with_data(id, SINT, ".word", buffer);
                break;
            case GFLOAT:
                snprintf(buffer, sizeof(buffer), "%0.2f", value->value.fval);
                add_sym_with_data(id, SFLOAT, ".float", buffer);
                break;
            default:
                error_logger_add(ERR_SYM_TYPE_NOT_EXIST, (char*)sym_type, id);
        }
    } else {
        switch (sym_type) {
            case SINT:
                add_sym_with_data(id, SINT, ".word", "0");
                break;
            case SFLOAT:
                add_sym_with_data(id, SFLOAT, ".float", "0.0");
                break;
            default:
                error_logger_add(ERR_SYM_TYPE_NOT_EXIST, (char*)sym_type, id);
        }
    }
}

void add_sym_with_data(const char* id, enum type sym_type, const char* data_type, const char* value) {
    if (!symtab_add_sym(id, sym_type)) return;
    mips_add_data(id, data_type, value);
}

expr get_symbol(const char* id) {
    sym* sym = symtab_get_sym(id);
    if (!sym) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return (expr){ .type = GVAR, .value.sval = (char*)id };
    } else {
        return (expr){ .type = GVAR, .value.sval = sym->sym };
    }
}



void handle_operation(const char* id, const char* op, expr* value) {
    sym* dest_entry = symtab_get_sym(id);
    if (!dest_entry) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }
    if (strcmp(op, "=") == 0) {
        handle_assignment(dest_entry, value);
        return;
    }

    expr dest = get_symbol(id);
    expr* result = compute_operation(dest, op, *value);
    if (!result) {
        return;
    }

    handle_assignment(dest_entry, result);
}

void handle_assignment(sym* dest, const expr* src) {
    switch (src->type) {
        case GVAR:
            sym* src_entry = symtab_get_sym(src->value.sval);
            if (!src_entry) {
                error_logger_add(ERR_SYM_NOT_EXIST, src->value.sval);
                return;
            }
            mips_assign_var_from_var(dest, src_entry);
            break;
        case GINT:
            mips_assign_var_i(dest, src->value.ival);
            break;
        case GFLOAT:
            mips_assign_var_f(dest, src->value.fval);
            break;
        default:
            error_logger_add(ERR_SYM_TYPE_NOT_EXIST, src->type, dest->sym);
            break;
    }
}

expr* compute_operation(expr expr1, const char* op, expr expr2) {
    expr* result = malloc(sizeof(expr));
    if (!result) {
        error_logger_add("Fail malloc"); //ERR_MALLOC_FAILED
        return NULL;
    }
    /*
    sym* sym1 = symtab_get_sym(expr1.value.sval);
    if (!sym1) {
        error_logger_add(ERR_SYM_NOT_EXIST, expr1.value.sval);
        return NULL;
    }
    char* valType = mips_get_data(sym1->sym, true);
    char* valValue = mips_get_data(sym1->sym, false);
    if (!valValue || !valType) {
        return NULL;
    }

    if (!check_types_compatibility(valType, expr2.type)) {
        error_logger_add("Pas bon type %s\n", dest->sym); //ERR_TYPE_MISMATCH
        return NULL;
    }*/

    if (expr1.type == GINT) {
        fprintf(stderr, "%d %s %d\n", expr1.value.ival, op, expr2.value.ival);
        int val1 = expr1.value.ival;
        int val2 = (expr2.type == GINT) ? expr2.value.ival : (int)expr2.value.fval;
        result->type = GINT;
        switch(op[0]) {
            case '+': result->value.ival = val1 + val2; break;
            case '-': result->value.ival = val1 - val2; break;
            case '*': result->value.ival = val1 * val2; break;
            case '/': 
                if (val2 == 0) {
                    error_logger_add("%s\n"); //ERR_DIV_BY_ZERO
                    return NULL;
                }
                result->value.ival = val1 / val2; 
                break;
            case '%':
                if (val2 == 0) {
                    error_logger_add("%s\n"); //ERR_DIV_BY_ZERO
                    return NULL;
                }
                result->value.ival = val1 % val2;
                break;
            default:
                error_logger_add("%s\n", op); //ERR_INVALID_OPERATOR
                return NULL;
        }
    } else if (expr1.type == GFLOAT) {
        fprintf(stderr, "%f %s %f\n", expr1.value.fval, op, expr2.value.fval);
        float val1 = expr1.value.fval;
        float val2 = (expr2.type == GFLOAT) ? expr2.value.fval : (float)expr2.value.ival;
        result->type = GFLOAT;
        switch(op[0]) {
            case '+': result->value.fval = val1 + val2; break;
            case '-': result->value.fval = val1 - val2; break;
            case '*': result->value.fval = val1 * val2; break;
            case '/': 
                if (val2 == 0.0f) {
                    error_logger_add("%s\n"); //ERR_DIV_BY_ZERO
                    return NULL;
                }
                result->value.fval = val1 / val2; 
                break;
            case '%':
                error_logger_add("%s\n"); //ERR_MOD_ON_FLOAT
                return NULL;
            default:
                error_logger_add("%s\n", op); //ERR_INVALID_OPERATOR
                return NULL;
        }
    }

    return result;
}

void printstr(char* str) {
    char strval[32];
    sprintf(strval, "str%d", str_counter++);
    mips_add_data(strval, ".asciiz", str);
    mips_print_str(strval);
}

void printid(char* id) {
    sym* entry = symtab_get_sym(id);
    if (!entry) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
    } else {
        mips_print_var(entry);
    }
}