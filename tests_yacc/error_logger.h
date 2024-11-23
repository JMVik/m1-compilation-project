#ifndef ERR_LOGGER_H
#define ERR_LOGGER_H

#include <stdarg.h>

#define MAX_ERR_LOGS 100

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

// Liste des strings d'erreurs
extern const char sym_already_exist_str[];
extern const char sym_not_exist_str[];
extern const char sym_type_not_exist_str[];
extern const char sym_memory_allocation_fail_str[];
extern const char sym_value_not_exist_str[];
extern const char data_not_exist_str[];

#endif