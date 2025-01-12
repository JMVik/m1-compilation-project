#include "types.h"

#include <stdio.h>
#include <stdlib.h>

#define STACK_INIT_CAPACITY 64

quad_kind op_type_to_quad_kind(const op_type type)
{
    switch (type)
    {
    case OP_PLUS:
        return QK_PLUS;
    case OP_MINUS:
        return QK_MINUS;
    case OP_UMINUS:
        return QK_UMINUS;
    case OP_MULT:
        return QK_MULT;
    case OP_DIV:
        return QK_DIV;
    case OP_MOD:
        return QK_MOD;
    default:
        fprintf(stderr, "TYPES_ERROR : Unknown op_type to quad_kind\n");
        exit(EXIT_FAILURE);
    }
}

quad_kind cmp_type_to_quad_kind(const cmp_type type)
{
    switch (type)
    {
    case CMP_GREATER:
        return QK_CMP_GT;
    case CMP_LESS:
        return QK_CMP_LT;
    case CMP_LESS_EQUAL:
        return QK_CMP_LE;
    case CMP_EQUAL:
        return QK_CMP_EQ;
    case CMP_NOT_EQUAL:
        return QK_CMP_NE;
    case CMP_GREATER_EQUAL:
        return QK_CMP_GE;
    default:
        fprintf(stderr, "TYPES_ERROR : Unknown cmp_type to quad_kind\n");
        exit(EXIT_FAILURE);
    }
}

op_type quad_kind_to_op_type(const quad_kind kind)
{
    switch (kind)
    {
    case QK_PLUS:
        return OP_PLUS;
    case QK_MINUS:
        return OP_MINUS;
    case QK_UMINUS:
        return OP_UMINUS;
    case QK_MULT:
        return OP_MULT;
    case QK_DIV:
        return OP_DIV;
    case QK_MOD:
        return OP_MOD;
    default:
        fprintf(stderr, "TYPES_ERROR : Unknown quad_kind to op_type\n");
        exit(EXIT_FAILURE);
    }
}

cmp_type quad_kind_to_cmp_type(const quad_kind kind)
{
    switch (kind)
    {
    case QK_CMP_GT:
        return CMP_GREATER;
    case QK_CMP_LT:
        return CMP_LESS;
    case QK_CMP_LE:
        return CMP_LESS_EQUAL;
    case QK_CMP_EQ:
        return CMP_EQUAL;
    case QK_CMP_NE:
        return CMP_NOT_EQUAL;
    case QK_CMP_GE:
        return CMP_GREATER_EQUAL;
    default:
        fprintf(stderr, "TYPES_ERROR : Unknown quad_kind to cmp_type\n");
        exit(EXIT_FAILURE);
    }
}

char *var_type_to_string(const var_type type)
{
    switch (type)
    {
    case VT_INT:
        return "int";
    case VT_FLOAT:
        return "float";
    case VT_FUNCTION:
        return "function";
    case VT_ARRAY:
        return "array";
    case VT_CONSTANT_INT:
        return "const_int";
    case VT_CONSTANT_FLOAT:
        return "const_float";
    case VT_STRING:
        return "string";
    case VT_TEMP_INT:
        return "temp_int";
    case VT_TEMP_FLOAT:
        return "temp_float";
    case VT_LABEL:
        return "label";
    case VT_ARRAY_REF:
        return "array_ref";
    default:
        return "Unknown var_type";
    }
}

char *quad_kind_to_string(const quad_kind kind)
{
    switch (kind)
    {
    case QK_PLUS:
        return "PLUS";
    case QK_MINUS:
        return "MINUS";
    case QK_UMINUS:
        return "UMINUS";
    case QK_MULT:
        return "MULT";
    case QK_DIV:
        return "DIV";
    case QK_MOD:
        return "MOD";
    case QK_COPY:
        return "COPY";
    case QK_CALL:
        return "CALL";
    case QK_CALLPRINT:
        return "CALLPRINT";
    case QK_CALLPRINTSTR:
        return "CALLPRINTSTR";
    case QK_CALLREAD:
        return "CALLREAD";
    case QK_GOTO:
        return "GOTO";
    case QK_LABEL:
        return "LABEL";
    case QK_CMP_GT:
        return "CMP_GT";
    case QK_CMP_LT:
        return "CMP_LT";
    case QK_CMP_GE:
        return "CMP_GE";
    case QK_CMP_LE:
        return "CMP_LE";
    case QK_CMP_EQ:
        return "CMP_EQ";
    case QK_CMP_NE:
        return "CMP_NE";
    case QK_RESERVE_STACK:
        return "RESERVE_STACK";
    case QK_COPY_TO_STACK:
        return "COPY_TO_STACK";
    case QK_RESTORE_STACK:
        return "RESTORE_STACK";
    case QK_RESTORE_VAR_STACK:
        return "RESTORE_VAR_STACK";
    case QK_SAVE_RA:
        return "SAVE_RA";
    case QK_RETURN:
        return "RETURN";
    case QK_RESTORE_RA:
        return "RESTORE_RA";
    case QK_ADDR_GET_VALUE:
        return "ADDR_GET_VALUE";
    case QK_ADDR_SET_VALUE:
        return "ADDR_SET_VALUE";
    case QK_COMPUTE_ADDR_OFFSET:
        return "COMPUTE_ADDR_OFFSET";
    case QK_ALLOC_ARRAY:
        return "ALLOC_ARRAY";
    case QK_TEMP_FREE:
        return "TEMP_FREE";
    case QK_MSG:
        return "MSG";
    case QK_IGNORE:
        return "IGNORE";
    case QK_CONVERT_TO_FLOAT:
        return "CONVERT_TO_FLOAT";
    default:
        return "Unknown quad_kind";
    }
}

expr_calls_stack* expr_calls_stack_init()
{
    expr_calls_stack* stack = malloc(sizeof(expr_calls_stack));
    stack->capacity = STACK_INIT_CAPACITY;
    stack->size = 0;
    stack->indexes_start_expr = malloc(STACK_INIT_CAPACITY * sizeof(int));
    if (stack->indexes_start_expr == NULL)
    {
        fprintf(stderr, "TYPES_ERROR : Could not allocate memory for expr_calls_stack\n");
        exit(EXIT_FAILURE);
    }
    stack->layer_has_calls = malloc(STACK_INIT_CAPACITY * sizeof(bool));
    if (stack->layer_has_calls == NULL)
    {
        fprintf(stderr, "TYPES_ERROR : Could not allocate memory for expr_calls_stack\n");
        exit(EXIT_FAILURE);
    }
    return stack;
}

void expr_calls_stack_free(const expr_calls_stack* stack)
{
    free(stack->indexes_start_expr);
    free(stack->layer_has_calls);
}

void expr_calls_stack_push(expr_calls_stack* stack, const int index)
{
    if (stack->size == stack->capacity)
    {
        stack->capacity *= 2;
        stack->indexes_start_expr = realloc(stack->indexes_start_expr, stack->capacity * sizeof(int));
        if (stack->indexes_start_expr == NULL)
        {
            fprintf(stderr, "TYPES_ERROR : Could not reallocate memory for expr_calls_stack\n");
            exit(EXIT_FAILURE);
        }
        stack->layer_has_calls = realloc(stack->layer_has_calls, stack->capacity * sizeof(bool));
        if (stack->layer_has_calls == NULL)
        {
            fprintf(stderr, "TYPES_ERROR : Could not reallocate memory for expr_calls_stack\n");
            exit(EXIT_FAILURE);
        }
    }
    stack->indexes_start_expr[stack->size] = index;
    stack->layer_has_calls[stack->size] = false;
    stack->size++;
}
