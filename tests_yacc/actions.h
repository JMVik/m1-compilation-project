#ifndef ACTIONS_H
#define ACTIONS_H

#include "types.h"
#include "symtab.h"
#include "mips.h"

void declare_symbol(const char* id, enum type sym_type, const expr* value);
expr get_symbol(const char* id);
void handle_assignment(const char* id, const expr* value);
void printstr(char* str);
void printid(char* id);

#endif