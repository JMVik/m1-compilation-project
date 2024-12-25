#include "types.h"

char* args_type_to_string(args_type type) {
    switch (type) {
        case ARGS_IN: return "in";
        case ARGS_OUT: return "out";
        case ARGS_INOUT: return "inout";
        default : return "Unknown args_type";
    }
}