#include "temp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

temp_regs *temp_reg = NULL;

#define TEMP_REG_INIT_CAPACITY 1024

void temp_reg_create(void)
{
    temp_reg = malloc(sizeof(temp_regs));
    temp_reg->capacity = TEMP_REG_INIT_CAPACITY;
    temp_reg->size = 0;
    temp_reg->reg = malloc(temp_reg->capacity * sizeof(char *));
    temp_reg->temp = malloc(temp_reg->capacity * sizeof(char *));
    if (temp_reg->reg == NULL || temp_reg->temp == NULL)
    {
        fprintf(stderr, "TEMP_ERROR : Failed to allocate memory for temp_regs.\n");
        exit(EXIT_FAILURE);
    }
}

void temp_reg_free(void)
{
    for (int i = 0; i < temp_reg->size; i++)
    {
        free(temp_reg->reg[i]);
        free(temp_reg->temp[i]);
    }
    free(temp_reg->reg);
    free(temp_reg->temp);
    free(temp_reg);
    temp_reg = NULL;
}

void temp_reg_add(const char *reg, const char *temp)
{
    if (temp_reg->size == temp_reg->capacity)
    {
        temp_reg->capacity *= 2;
        temp_reg->reg = realloc(temp_reg->reg, temp_reg->capacity * sizeof(char *));
        if (temp_reg->reg == NULL)
        {
            fprintf(stderr, "TEMP_ERROR : Failed to reallocate memory for temp_regs.\n");
            exit(EXIT_FAILURE);
        }
    }
    temp_reg->reg[temp_reg->size] = strdup(reg);
    temp_reg->temp[temp_reg->size] = strdup(temp);
    temp_reg->size++;
}

char *temp_reg_get(const char *temp)
{
    for (int i = 0; i < temp_reg->size; i++)
    {
        if (strcmp(temp_reg->temp[i], temp) == 0)
            return temp_reg->reg[i];
    }
    return NULL;
}

void temp_reg_delete(const char *temp)
{
    for (int i = 0; i < temp_reg->size; i++)
    {
        if (strcmp(temp_reg->temp[i], temp) == 0)
        {
            // TODO: déplacer tous les prochains ?
            free(temp_reg->reg[i]);
            free(temp_reg->temp[i]);
            return;
        }
    }
}
