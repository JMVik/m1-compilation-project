#ifndef TYPES_H
#define TYPES_H

enum type { GINT, GFLOAT, GVAR, GFUNC };

typedef struct expr {
    enum type type;
    union {
        int ival;
        float fval;
        char* sval;
    } value;
} expr;

#endif // TYPES_H