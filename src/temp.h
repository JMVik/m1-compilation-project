#ifndef TEMP_H
#define TEMP_H

typedef struct temp_regs
{
    char **reg;
    char **temp;
    int capacity;
    int size;
} temp_regs;

extern temp_regs *temp_reg;

void temp_reg_create(void);
void temp_reg_free(void);
void temp_reg_add(const char *reg, const char *temp);
char *temp_reg_get(const char *temp);
void temp_reg_delete(const char *temp);

#endif // TEMP_H