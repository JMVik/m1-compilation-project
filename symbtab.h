#ifndef SYMBTAB_H
#define SYMBTAB_H

typedef struct SymbTab {
    int ind;
    char* tab[100];
} SymbTab;

extern SymbTab st;

int add_identifier(char *text);
int find_index_for_identifier(char *text);
char* find_identifier(int index);
void initiate_symbtab();
void print_symbtab();

#endif