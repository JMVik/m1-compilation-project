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



void handle_operation(const char* id, const char* op, const expr* value) {
    sym* dest_entry = symtab_get_sym(id);
    if (!dest_entry) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }

    if (strcmp(op, "=") == 0) {
        handle_assignment(dest_entry, value);
        return;
    }

    expr result;
    if (!compute_operation(dest_entry, op, value, &result)) {
        return;
    }

    handle_assignment(dest_entry, &result);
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

bool compute_operation(sym* dest, const char* op, const expr* src, expr* result) {
    expr dest_val;
    char* valValue = mips_get_data(dest->sym, false);
    if (!valValue) {
        return false;
    }

    if (!check_types_compatibility(dest_val.type, src->type)) {
        error_logger_add("Pas bon type %s\n", dest->sym); //ERR_TYPE_MISMATCH
        return false;
    }

    if (dest_val.type == GINT) {
        int val1 = dest_val.value.ival;
        int val2 = (src->type == GINT) ? src->value.ival : (int)src->value.fval;
        
        result->type = GINT;
        switch(op[0]) {
            case '+': result->value.ival = val1 + val2; break;
            case '-': result->value.ival = val1 - val2; break;
            case '*': result->value.ival = val1 * val2; break;
            case '/': 
                if (val2 == 0) {
                    error_logger_add("%s\n", dest->sym); //ERR_DIV_BY_ZERO
                    return false;
                }
                result->value.ival = val1 / val2; 
                break;
            case '%':
                if (val2 == 0) {
                    error_logger_add("%s\n", dest->sym); //ERR_DIV_BY_ZERO
                    return false;
                }
                result->value.ival = val1 % val2;
                break;
            default:
                error_logger_add("%s\n", op); //ERR_INVALID_OPERATOR
                return false;
        }
    } else if (dest_val.type == GFLOAT) {
        float val1 = dest_val.value.fval;
        float val2 = (src->type == GFLOAT) ? src->value.fval : (float)src->value.ival;
        
        result->type = GFLOAT;
        switch(op[0]) {
            case '+': result->value.fval = val1 + val2; break;
            case '-': result->value.fval = val1 - val2; break;
            case '*': result->value.fval = val1 * val2; break;
            case '/': 
                if (val2 == 0.0f) {
                    error_logger_add("%s\n", dest->sym); //ERR_DIV_BY_ZERO
                    return false;
                }
                result->value.fval = val1 / val2; 
                break;
            case '%':
                error_logger_add("%s\n", dest->sym); //ERR_MOD_ON_FLOAT
                return false;
            default:
                error_logger_add("%s\n", op); //ERR_INVALID_OPERATOR
                return false;
        }
    }

    return true;
}

bool check_types_compatibility(enum type type1, enum type type2) {
    return (type1 == type2) || 
           (type1 == GINT && type2 == GFLOAT) ||
           (type1 == GFLOAT && type2 == GINT);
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