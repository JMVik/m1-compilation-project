#ifndef ACTIONS_DECLARATIONS_H
#define ACTIONS_DECLARATIONS_H

#include "../symtab.h"

void declare_variable(const char *id, bool from_loc);
void declare_variable_assign(const char *id, symbol *value, bool from_loc);
void declare_array(bool from_loc);
void start_array_declaration(const char *id);
void start_dimension(void);
void add_dimension_to_array(symbol *dim);
void allocate_array(symbol *sym_array);

void start_instruction(void);
void end_instruction(void);

extern bool expr_has_calls;
extern bool expr_has_par;
extern bool expr_has_calls_without_par;
extern bool expr_has_at_least_one_call_par;
extern int expr_numbers;
extern int expr_calls_numbers;

extern expr_calls_stack* expr_par_call_stack;

#endif // ACTIONS_DECLARATIONS_H