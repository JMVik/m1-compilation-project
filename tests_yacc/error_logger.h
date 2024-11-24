#ifndef ERR_LOGGER_H
#define ERR_LOGGER_H

#include <stdarg.h>

#define MAX_ERR_LOGS 100

// Liste des strings d'erreurs
#define ERR_SYM_ALREADY_EXIST "Symbol '%s' already exists."
#define ERR_SYM_NOT_EXIST "Symbol '%s' doesn't exist."
#define ERR_SYM_TYPE_NOT_EXIST "Unhandled value type '%s' for '%s'."
#define ERR_SYM_MEMORY_ALLOCATION_FAIL "Memory allocation failed while retrieving symbol '%s'."
#define ERR_SYM_VALUE_NOT_EXIST "Symbol '%s' not found in data segment."
#define ERR_DATA_NOT_EXIST "Data '%s' not found in data segment."
#define ERR_SEGMENT_LIMIT_REACHED "%s segment limit exceeded (limit: %d)"

typedef struct {
    char* errors[MAX_ERR_LOGS];
    int error_lines[MAX_ERR_LOGS];
    char* error_contexts[MAX_ERR_LOGS];
    int nb_errors;
    int max_errors;
    char* filename;
} error_logger;

extern error_logger* logger;

void error_logger_init(const char* filename);
void error_logger_free();
void error_logger_add(const char* format, ...);
void print_logged_errors();

#endif