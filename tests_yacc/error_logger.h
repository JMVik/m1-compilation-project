#ifndef ERR_LOGGER_H
#define ERR_LOGGER_H

typedef struct {
    char** errors;
    int* error_lines;
    char** error_contexts;
    int nb_errors;
    int max_errors;
    char* filename;
} error_logger;

void error_logger_init(error_logger* logger, int max_errors, const char* filename);
void error_logger_add(error_logger* logger, char* error_message, int line);
void error_logger_free(error_logger* logger);
char* get_line_from_file(const char* filename, int line_number);
void trim_leading_spaces(char *line);

#endif