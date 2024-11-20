#include "error_logger.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

void error_logger_init(error_logger* logger, int max_errors, const char* filename) {
    logger->errors = malloc(max_errors * sizeof(char*));
    logger->error_lines = malloc(max_errors * sizeof(int));
    logger->error_contexts = malloc(max_errors * sizeof(char*));
    logger->nb_errors = 0;
    logger->max_errors = max_errors;
    logger->filename = strdup(filename);
}

void error_logger_add(error_logger* logger, char* error_message, int line) {
    if (logger->nb_errors < logger->max_errors) {
        char* context = get_line_from_file(logger->filename, line);
        logger->errors[logger->nb_errors] = strdup(error_message);
        logger->error_lines[logger->nb_errors] = line;
        logger->error_contexts[logger->nb_errors] = strdup(context);
        logger->nb_errors++;
        free(context);
    } else {
        fprintf(stderr, "Error log full: unable to log '%s'\n", error_message);
    }
}

void error_logger_free(error_logger* logger) {
    for (int i = 0; i < logger->nb_errors; i++) {
        free(logger->errors[i]);
        free(logger->error_contexts[i]);
    }
    free(logger->errors);
    free(logger->error_lines);
    free(logger->error_contexts);
    free(logger->filename);
}

char* get_line_from_file(const char* filename, int line_number) {
    FILE* file = fopen(filename, "r");
    if (!file) return NULL;

    static char buffer[256];
    int current_line = 1;

    while (fgets(buffer, sizeof(buffer), file)) {
        if (current_line == line_number) {
            fclose(file);
            trim_leading_spaces(buffer);
            return strdup(buffer);
        }
        current_line++;
    }

    fclose(file);
    return NULL;
}

void trim_leading_spaces(char *line) {
    char *start = line;

    while (isspace((unsigned char)*start)) {
        start++;
    }

    if (start != line) {
        memmove(line, start, strlen(start) + 1);
    }
}