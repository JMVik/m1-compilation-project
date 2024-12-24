#ifndef TYPES_H
#define TYPES_H

#define MAX_NB_ARGS 16

enum type { GINT, GFLOAT, GVAR, GFUNC };

typedef struct expr {
    enum type type;
    union {
        int ival;
        float fval;
        char* sval;
    } value;
} expr;

typedef struct arglist {
    char* sym[MAX_NB_ARGS];
    enum type types[MAX_NB_ARGS];
    int nb;
} arglist;

void init_arglist(arglist* arglist);
void add_to_arglist(arglist* arglist, const expr* id);

#endif // TYPES_H