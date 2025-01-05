#include "types.h"

quad_kind op_type_to_quad_kind(const op_type type)
{
    switch (type)
    {
    case OP_PLUS:
        return QK_PLUS;
    case OP_MINUS:
        return QK_MINUS;
    case OP_UMINUS:
        return QK_UMINUS;
    case OP_MULT:
        return QK_MULT;
    case OP_DIV:
        return QK_DIV;
    case OP_MOD:
        return QK_MOD;
    default:
        return QK_COPY;
    }
}

op_type quad_kind_to_op_type(const quad_kind kind)
{
    switch (kind)
    {
    case QK_PLUS:
        return OP_PLUS;
    case QK_MINUS:
        return OP_MINUS;
    case QK_UMINUS:
        return OP_UMINUS;
    case QK_MULT:
        return OP_MULT;
    case QK_DIV:
        return OP_DIV;
    case QK_MOD:
        return OP_MOD;
    default:
        return OP_EQUAL;
    }
}

char *var_type_to_string(const var_type type)
{
    switch (type)
    {
    case VT_INT:
        return "int";
    case VT_FLOAT:
        return "float";
    case VT_FUNCTION:
        return "function";
    case VT_ARRAY:
        return "array";
    case VT_CONSTANT_INT:
        return "const_int";
    case VT_CONSTANT_FLOAT:
        return "const_float";
    case VT_STRING:
        return "string";
    case VT_TEMP_INT:
        return "temp_int";
    case VT_TEMP_FLOAT:
        return "temp_float";
    default:
        return "Unknown var_type";
    }
}

char *quad_kind_to_string(const quad_kind kind)
{
    switch (kind)
    {
    case QK_PLUS:
        return "PLUS";
    case QK_MINUS:
        return "MINUS";
    case QK_UMINUS:
        return "UMINUS";
    case QK_MULT:
        return "MULT";
    case QK_DIV:
        return "DIV";
    case QK_MOD:
        return "MOD";
    case QK_COPY:
        return "COPY";
    case QK_CALL:
        return "CALL";
    case QK_CALLPRINT:
        return "CALLPRINT";
    case QK_CALLPRINTSTR:
        return "CALLPRINTSTR";
    default:
        return "Unknown quad_kind";
    }
}
