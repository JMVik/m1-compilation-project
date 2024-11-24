#ifndef ACTIONS_H
#define ACTIONS_H

#include "types.h"
#include "symtab.h"
#include "mips.h"

void declare_symbol(const char* id, enum type sym_type, const expr* value);
expr get_symbol(const char* id);

void handle_operation(const char* id, const char* op, const expr* value);
void handle_assignment(sym* dest, const expr* src);
bool compute_operation(sym* dest, const char* op, const expr* src, expr* result);
bool check_types_compatibility(enum type type1, enum type type2);

void printstr(char* str);
void printid(char* id);

#endif