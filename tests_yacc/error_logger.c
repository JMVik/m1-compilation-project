#include "error_logger.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void error_logger_init(error_logger* logger, int max_errors) {
    logger->errors = malloc(max_errors * sizeof(char*));
    logger->nb_errors = 0;
    logger->max_errors = max_errors;
}

void error_logger_add(error_logger* logger, char* error_message) {
    if (logger->nb_errors < logger->max_errors) {
        logger->errors[logger->nb_errors++] = strdup(error_message);
    } else {
        fprintf(stderr, "Error log full: unable to log '%s'\n", error_message);
    }
}

void error_logger_free(error_logger* logger) {
    for (int i = 0; i < logger->nb_errors; i++) {
        free(logger->errors[i]);
    }
    free(logger->errors);
}