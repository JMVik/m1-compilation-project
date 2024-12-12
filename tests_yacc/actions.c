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
    if (!value) {
        error_logger_add(ERR_NO_VALUE);
        return;
    }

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
            char* value = mips_get_data(src_entry->sym, false);
            if (!value) {
                error_logger_add(ERR_DATA_NOT_EXIST, src_entry->sym);
                return;
            }
            if (src_entry->type == SINT) {
                mips_assign_var_i(dest, atoi(value));
            } else if (src_entry->type == SFLOAT) {
                mips_assign_var_f(dest, atof(value));
            }
            break;
        case GINT:
            if (dest->type == SFLOAT) {
                char str_value[32];
                snprintf(str_value, sizeof(str_value), "%d", src->value.ival);
                mips_assign_var_f(dest, atof(str_value));
            } else {
                char str_value[32];
                snprintf(str_value, sizeof(str_value), "%d", src->value.ival);
                mips_assign_var_i(dest, atoi(str_value));
            }
            break;
        case GFLOAT:
            if (dest->type == SINT) {
                char str_value[32];
                snprintf(str_value, sizeof(str_value), "%f", src->value.fval);
                mips_assign_var_i(dest, atoi(str_value));
            } else {
                char str_value[32];
                snprintf(str_value, sizeof(str_value), "%f", src->value.fval);
                mips_assign_var_f(dest, atof(str_value));
            }
            break;
        default:
            error_logger_add(ERR_SYM_TYPE_NOT_EXIST, src->type, dest->sym);
            break;
    }
}

void get_expr_value(expr expr, char** type, char** value) {
    switch (expr.type) {
        case GVAR:
            sym* sym = symtab_get_sym(expr.value.sval);
            if (!sym) {
                error_logger_add(ERR_SYM_NOT_EXIST, expr.value.sval);
                return;
            }
            *type = strdup(mips_get_data(sym->sym, true));
            *value = strdup(mips_get_data(sym->sym, false));
            if (!*type || !*value) {
                return;
            }
            break;
        case GINT:
            *type = strdup(".word");
            *value = (char*)malloc(32);
            if (*value) {
                snprintf(*value, 32, "%d", expr.value.ival);
            }
            break;
        case GFLOAT:
            *type = ".float";
            *value = (char*)malloc(32);
            if (*value) {
                snprintf(*value, 32, "%0.f", expr.value.fval);
            }
            break;
        default:
            error_logger_add(ERR_TYPE_MISMATCH, expr.value.sval, expr.type);
            return;
    }
}

expr* compute_operation(expr expr1, const char* op, expr expr2) {
    expr* result = malloc(sizeof(expr));
    if (!result) {
        error_logger_add(ERR_MALLOC_FAILED);
        return NULL;
    }
    char* type1 = NULL;
    char* value1 = NULL;
    char* type2 = NULL;
    char* value2 = NULL;

    get_expr_value(expr1, &type1, &value1);
    get_expr_value(expr2, &type2, &value2);

    if (!type1 || !type2 || !value1 || !value2) {
        return NULL;
    }

    if (!check_types_compatibility(type1, type2)) {
        error_logger_add(ERR_TYPE_COMPATIBILITY, type1, type2);
        return NULL;
    }

    result->type = (strcmp(type1, ".float") == 0 || strcmp(type2, ".float") == 0) ? GFLOAT : GINT;
    switch(op[0]) {
        case '+':
            if (strcmp(type1, ".float") == 0 || strcmp(type2, ".float") == 0) {
                result->value.fval = atof(value1) + atof(value2);
            } else {
                result->value.ival = atoi(value1) + atoi(value2);
            }
            break;
        case '-':
            if (strcmp(type1, ".float") == 0 || strcmp(type2, ".float") == 0) {
                result->value.fval = atof(value1) - atof(value2);
            } else {
                result->value.ival = atoi(value1) - atoi(value2);
            }
            break;
        case '*':
            if (strcmp(type1, ".float") == 0 || strcmp(type2, ".float") == 0) {
                result->value.fval = atof(value1) * atof(value2);
            } else {
                result->value.ival = atoi(value1) * atoi(value2);
            }
            break;
        case '/':
            if (strcmp(type1, ".float") == 0 || strcmp(type2, ".float") == 0) {
                if (atof(value2) == 0.0f) {
                    error_logger_add(ERR_DIV_BY_ZERO);
                    return NULL;
                }
                result->value.fval = atof(value1) / atof(value2);
            } else {
                if (atoi(value2) == 0) {
                    error_logger_add(ERR_DIV_BY_ZERO);
                    return NULL;
                }
                result->value.ival = atoi(value1) / atoi(value2);
            }
            break;
        case '%':
            if (strcmp(type1, ".float") == 0 || strcmp(type2, ".float") == 0) {
                error_logger_add(ERR_MOD_ON_FLOAT);
                return NULL;
            }
            if (atoi(value2) == 0) {
                error_logger_add(ERR_DIV_BY_ZERO);
                return NULL;
            }
            result->value.ival = atoi(value1) % atoi(value2);
            break;
        default:
            error_logger_add(ERR_INVALID_OPERATOR, op);
            return NULL;
    }

    return result;
}

bool check_types_compatibility(char* symType1, char* symType2) {
    return (strcmp(symType1, symType2) == 0)
        || (strcmp(symType1, ".word") == 0 && strcmp(symType2, ".float") == 0) ||
           (strcmp(symType1, ".float") == 0 && strcmp(symType2, ".word") == 0);
}

expr* handle_unary_minus(expr expr1) {
    expr* res = malloc(sizeof(expr));
    if (!res) {
        error_logger_add(ERR_MALLOC_FAILED);
        return NULL;
    }

    switch (expr1.type) {
        case GVAR:
            sym* sym = symtab_get_sym(expr1.value.sval);
            if (!sym) {
                error_logger_add(ERR_SYM_NOT_EXIST, expr1.value.sval);
                return NULL;
            }
            char* type = mips_get_data(sym->sym, true);
            char* value = mips_get_data(sym->sym, false);
            if (!type || !value) {
                error_logger_add(ERR_DATA_NOT_EXIST, sym->sym);
                return NULL;
            }
            if (strcmp(type, ".word") == 0) {
                res->type = GINT;
                res->value.ival = -atoi(value);
            } else if (strcmp(type, ".float") == 0) {
                res->type = GFLOAT;
                res->value.fval = -atof(value);
            } else {
                error_logger_add(ERR_TYPE_MISMATCH, expr1.value.sval, expr1.type);
                return NULL;
            }
            break;
        case GINT:
            res->type = GINT;
            res->value.ival = -expr1.value.ival;
            break;
        case GFLOAT:
            res->type = GFLOAT;
            res->value.fval = -expr1.value.fval;
            break;
        default:
            error_logger_add(ERR_TYPE_MISMATCH, expr1.value.sval, expr1.type);
            break;
    }

    return res;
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
    fprintf(stderr, "Print id: %s\n", id);
}



void begin_function_declaration(const char* name) {
    if (!name) {
        fprintf(stderr, "No function name provided\n"); // TODO: Error handling
        return;
    }

    fprintf(stderr, "Begin function declaration: %s\n", name);
    if (strcmp(name, "Main") != 0) {
        mips_add_function(name);
        symtab_add_sym(name, GFUNC);
    }
    mips_set_current_function(name);
}

void end_function_declaration() {
    if (current_function && strcmp(current_function->name, "Main") != 0) {
        //add_instruction("jr $ra");
    }
    current_function = NULL;
    fprintf(stderr, "End function declaration\n");
}