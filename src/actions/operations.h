#ifndef ACTIONS_OPERATIONS_H
#define ACTIONS_OPERATIONS_H

#include "../symtab.h"

void handle_assign(const char *id, op_type op, symbol *value);
void handle_assign_array(symbol *ref, op_type op, symbol *value);
void start_array_ref(const char *id);
symbol* finish_array_ref(void);
void compute_array_dim(symbol *dim_index);

void check_alloc_array(symbol *sym_maybe_used_for_dim);

symbol* expr_get_array_ref(symbol *array_ref);

extern symbol *global_array_ref;
extern symbol *global_array_index_res;

#endif // ACTIONS_OPERATIONS_H