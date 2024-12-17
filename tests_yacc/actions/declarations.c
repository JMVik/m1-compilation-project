#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "declarations.h"
#include "../error_logger.h"
#include "../mips.h"

void add_sym_with_data(const char* id, enum type sym_type, const char* data_type, const char* value);

void declarations_declare_symbol(const char* id, enum type sym_type, const expr* value) {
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