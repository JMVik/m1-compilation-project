#ifndef ERR_LOGGER_H
#define ERR_LOGGER_H

typedef struct {
    char** errors;
    int nb_errors;
    int max_errors;
} error_logger;

void error_logger_init(error_logger* logger, int max_errors);
void error_logger_add(error_logger* logger, char* error_message);
void error_logger_free(error_logger* logger);

#endif