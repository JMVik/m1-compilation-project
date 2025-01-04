#ifndef ACTIONS_FUNCTIONS_H
#define ACTIONS_FUNCTIONS_H

#include "../types.h"

#define MAX_PENDING_CALLS 100

typedef struct pending_call {
    char* name;
    int line;
} pending_call;

typedef struct pending_calls {
    pending_call calls[100];
    int nb;
} pending_calls;

extern pending_calls* pc;

void begin_function_declaration(const char* name);
void end_function_declaration(void);

void function_define_arguments(arglist* args, args_type type);
void declare_function_arguments(void);

void pending_calls_init(void);
void pending_calls_free(void);
void check_pending_calls(void);
void handle_func_call(const char* id);

void end_program_declaration(void);

iter* get_new_iter(const char* id, expr* start, expr* stop);
void function_define_iterlist(iterlist* iterlist);
void declare_function_iterations(void);

#endif