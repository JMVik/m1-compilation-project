#include "types.h"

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
    case VT_CONSTANT:
        return "const";
    case VT_STRING:
        return "string";
    default:
        return "Unknown var_type";
    }
}