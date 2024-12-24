#include "types.h"

#include <string.h>

void init_arglist(arglist *arglist) {
    arglist->nb = 0;
}

void add_to_arglist(arglist *arglist, const expr *id) {
    arglist->sym[arglist->nb] = strdup(id->value.sval);
    arglist->types[arglist->nb++] = id->type;
}
