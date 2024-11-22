#include "error_logger.h"
#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

error_logger* logger = NULL;

char* get_line_from_file(const char* filename);
void trim_leading_spaces(char *line);

void error_logger_init(const char* filename) {
    logger = malloc(sizeof(error_logger));
    logger->errors = malloc(MAX_ERR_LOGS * sizeof(char*));
    logger->error_lines = malloc(MAX_ERR_LOGS * sizeof(int));
    logger->error_contexts = malloc(MAX_ERR_LOGS * sizeof(char*));
    logger->nb_errors = 0;
    logger->max_errors = MAX_ERR_LOGS;
    logger->filename = strdup(filename);
}

void error_logger_add(char* error_message) {
    if (logger->nb_errors < logger->max_errors) {
        char* context = get_line_from_file(logger->filename);
        logger->errors[logger->nb_errors] = strdup(error_message);
        logger->error_lines[logger->nb_errors] = yylineno;
        logger->error_contexts[logger->nb_errors] = strdup(context);
        logger->nb_errors++;
        free(context);
    } else {
        fprintf(stderr, "Error log full: unable to log '%s'\n", error_message);
    }
}

void error_logger_free() {
    for (int i = 0; i < logger->nb_errors; i++) {
        free(logger->errors[i]);
        free(logger->error_contexts[i]);
    }
    free(logger->errors);
    free(logger->error_lines);
    free(logger->error_contexts);
    free(logger->filename);
}

char* get_line_from_file(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) return NULL;

    static char buffer[256];
    int current_line = 1;

    while (fgets(buffer, sizeof(buffer), file)) {
        if (current_line == yylineno) {
            fclose(file);
            trim_leading_spaces(buffer);
            return strdup(buffer);
        }
        current_line++;
    }

    fclose(file);
    return NULL;
}

void trim_leading_spaces(char* line) {
    char* start = line;
    while (isspace((unsigned char)* start)) {
        start++;
    }
    if (start != line) {
        memmove(line, start, strlen(start) + 1);
    }
}