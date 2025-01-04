#ifndef ACTIONS_CONDITIONS_H
#define ACTIONS_CONDITIONS_H

#include "../types.h"

void handle_start_condition(expr* left_expr, cmp_type cmp, expr* right_expr);
void handle_finish_condition_true(void);
void handle_finish_condition_false(void);

#endif // ACTIONS_CONDITIONS_H