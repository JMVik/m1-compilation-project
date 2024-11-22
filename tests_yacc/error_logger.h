#ifndef ERR_LOGGER_H
#define ERR_LOGGER_H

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
void error_logger_add(char* error_message);
void error_logger_free();
void print_logged_errors();

#endif