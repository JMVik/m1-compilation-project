#ifndef ERROR_LOGGER_H
#define ERROR_LOGGER_H

#include <stdbool.h>

#define RED "\033[0;31m"
#define BLUE "\033[0;34m"
#define YELLOW "\033[0;33m"
#define NC "\033[0m" // No Color

#define MAX_ERR_LOGS 100

// Symboles
#define ERR_SYM_ALREADY_EXIST "Symbol '%s' already exists."
#define ERR_SYM_NOT_EXIST "Symbol '%s' doesn't exist."
#define ERR_SYM_TYPE_NOT_EXIST "Unhandled value type '%s' for '%s'."
#define ERR_SYM_MEMORY_ALLOCATION_FAIL "Memory allocation failed while retrieving symbol '%s'."
#define ERR_SYM_VALUE_NOT_EXIST "Symbol '%s' not found in data segment."
#define ERR_SYM_IS_NOT_A_VAR "Symbol '%s' is not a variable"
#define ERR_SYM_IS_NOT_A_FUNCTION "Symbol '%s' is not a callable."
#define ERR_SYM_IS_NOT_AN_ARRAY "Symbol '%s' is not an array."

// Expressions
#define ERR_EXPR_TYPE_NOT_MANAGED "Expression of type '%s' should not be used here."

// Mips_output
#define ERR_DATA_NOT_EXIST "Data '%s' not found in data segment."
#define ERR_SEGMENT_LIMIT_REACHED "%s segment limit exceeded (limit: %d)"
#define ERR_NO_CURRENT_FUNCTION "No current function set."
#define ERR_TEMP_NOT_FOUND "Temporary register '%s' not found."

// Calculs
#define ERR_TYPE_MISMATCH "Type of '%s' (%d) mismatch."
#define ERR_TYPE_COMPATIBILITY "Incompatible types '%s' and '%s'."
#define ERR_DIV_BY_ZERO "Division by zero."
#define ERR_MOD_ON_FLOAT "Modulo operation on float."
#define ERR_INVALID_OPERATOR "Invalid operator '%s'."

// Conditions
#define ERR_COND_TYPE_COMPATIBILITY "Incompatible types '%s' and '%s'."

// Fonctions
#define ERR_NO_NAME_PROVIDED "No name provided for function."
#define ERR_FUNC_NEVER_DECLARED "Function '%s' called but never defined."
#define ERR_SYM_NOT_A_FUNCTION "Symbol '%s' is not a function."
#define ERR_UNKNOWN_ARG_TYPE "Unknown argument type '%s'."
#define ERR_FUNC_NO_OUT_VAR "Function '%s' has no out variable"
#define ERR_FUNC_HAS_NO_RETURN "Function '%s' has no out/inout variable."

// Tableaux
#define ERR_ARRAY_DIM_MISMATCH "Array '%s' dimension mismatch %d (%d given)"
#define ERR_ARRAY_DIM_TYPE_NOT_ALLOWED "Array '%s' dimension of type '%s' not allowed."
#define ERR_ARRAY_INDEX_TYPE_NOT_ALLOWED "Array '%s' index of type '%s' not allowed."
#define ERR_ARRAY_VALUE_TYPE_NOT_ALLOWED "Array '%s' value of type '%s' not allowed."
#define ERR_ARRAY_NOT_DECLARED "Array not declared, update it."
#define ERR_ARRAY_REF_NOT_EXIST "Array reference not found."

// Autres
#define ERR_MALLOC_FAILED "Memory allocation failed."
#define ERR_NO_VALUE "No value provided for '%s'."

// Warning
#define WARN_ARRAY_ALREADY_ALLOCATED "Array '%s' already allocated."
#define WARN_FUNC_MULTIPLE_OUT "Function '%s' has multiple out/inout variables."

typedef struct error_logger
{
    char *error_message;
    int error_line;
    char *error_context;
    bool isError;
} error_logger;

typedef struct error_logger_list
{
    error_logger *errors;
    int nb_errors;
    int max_errors;
    char *filename;
} error_logger_list;

extern error_logger_list *logger;

void error_logger_init(const char *filename);
void error_logger_free(void);
void error_logger_add(const char *format, ...);
void error_logger_add_with_line(const char *format, int line_number, ...);
void warning_logger_add(const char *format, ...);
bool check_errors(void);
void print_logged_errors(void);

#endif // ERROR_LOGGER_H