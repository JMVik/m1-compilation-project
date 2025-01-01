#ifndef ACTIONS_IO_H
#define ACTIONS_IO_H

#include "../types.h"

void printstr(const char* str);
void printid(char* id);
void print_res_func(char* func_name);
void handle_read(char* id);
void print_array_value(char* id, exprlist* exprlist);

#endif