#ifndef ACTIONS_IO_H
#define ACTIONS_IO_H

#include "../symtab.h"

void printstr(const char *str);
void printid(const char *id);
void readid(const char *id);
void printrescall(const char *id);
void print_array_value(symbol *array);

#endif // ACTIONS_IO_H