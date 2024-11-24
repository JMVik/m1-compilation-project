#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "actions.h"
#include "symtab.h"
#include "types.h"
#include "error_logger.h"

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
                    if (!symtab_add_sym(id, SINT)) return;
                    mips_add_data(id, ".word", valValue);
                } else if (strcmp(valType, ".float") == 0) {
                    if (!symtab_add_sym(id, SFLOAT)) return;
                    mips_add_data(id, ".float", valValue);
                } else {
                    error_logger_add(ERR_SYM_TYPE_NOT_EXIST, (char*)sym_type);
                }
                break;
            case GINT:
                if (!symtab_add_sym(id, SINT)) return;
                snprintf(buffer, sizeof(buffer), "%d", value->value.ival);
                mips_add_data(id, ".word", buffer);
                break;
            case GFLOAT:
                if (!symtab_add_sym(id, SFLOAT)) return;
                snprintf(buffer, sizeof(buffer), "%0.2f", value->value.fval);
                mips_add_data(id, ".float", buffer);
                break;
            default:
                error_logger_add(ERR_SYM_TYPE_NOT_EXIST, (char*)sym_type);
        }
    } else {
        if (!symtab_add_sym(id, sym_type)) return;
        switch (sym_type) {
            case SINT:
                mips_add_data(id, ".word", "0");
                break;
            case SFLOAT:
                mips_add_data(id, ".float", "0.0");
                break;
            default:
                error_logger_add(ERR_SYM_TYPE_NOT_EXIST, (char*)sym_type);
        }
    }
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

void handle_assignment(const char* id, const expr* value) {
    sym* entry = symtab_get_sym(id);
    if (!entry) {
        error_logger_add(ERR_SYM_NOT_EXIST, id);
        return;
    }

    switch (value->type) {
        case GVAR:
            sym* src_entry = symtab_get_sym(value->value.sval);
            if (!src_entry) {
                error_logger_add(ERR_SYM_NOT_EXIST, value->value.sval);
                break;
            }
            mips_assign_var_from_var(entry, src_entry);
            break;
        case GINT:
            mips_assign_var_i(entry, value->value.ival);
            break;
        case GFLOAT:
            mips_assign_var_f(entry, value->value.fval);
            break;
        default:
            error_logger_add(ERR_SYM_TYPE_NOT_EXIST, value->type);
    }
}

void printstr(char* str) {
    char strval[32];
    sprintf(strval, "str%d", str_counter++);
    mips_add_data(strval, ".asciiz", str);
    mips_print_str(strval);
}

void printid(char* id) {
    sym* entry = symtab_get_sym(id);
    if (!entry){
        fprintf(stderr, "ah oue ?");
        error_logger_add(ERR_SYM_NOT_EXIST, id);
    } else {
        mips_print_var(entry);
    }
}