#include "error_logger.h"
#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>

error_logger* logger = NULL;

char* get_line_from_file(const char* filename);
void trim_leading_spaces(char *line);

// Liste des strings d'erreurs
const char sym_already_exist_str[] = "Symbol '%s' already exists.";
const char sym_not_exist_str[] = "Symbol '%s' doesn't exist.";
const char sym_type_not_exist_str[] = "Symbol type '%s' doesn't exist.";
const char sym_memory_allocation_fail_str[] = "Memory allocation failed while retrieving symbol '%s'.";
const char sym_value_not_exist_str[] = "Symbol '%s' not found in data segment.";
const char data_not_exist_str[] = "Data '%s' not found in data segment.";

//
// Fonctions d'initialisation et de destruction
//
void error_logger_init(const char* filename) {
    logger = malloc(sizeof(error_logger));
    if (!logger) {
        fprintf(stderr, "Failed to allocate memory for error logger.\n");
        exit(EXIT_FAILURE);
    }
    logger->nb_errors = 0;
    logger->max_errors = MAX_ERR_LOGS;
    logger->filename = strdup(filename);
    if (!logger->filename) {
        fprintf(stderr, "Failed to allocate memory for filename.\n");
        free(logger);
        exit(EXIT_FAILURE);
    }
}

void error_logger_free() {
    if (!logger) return;
    for (int i = 0; i < logger->nb_errors; i++) {
        free(logger->errors[i]);
        free(logger->error_contexts[i]);
    }
    free(logger->filename);
    free(logger);
}

//
// Fonction d'ajout d'erreur
//
void error_logger_add(const char* format, ...) {
    if (logger->nb_errors < logger->max_errors) {
        va_list args;
        va_start(args, format);
        char error_msg[512];
        vsnprintf(error_msg, sizeof(error_msg), format, args);
        va_end(args);

        char* context = get_line_from_file(logger->filename);

        logger->errors[logger->nb_errors] = strdup(error_msg);
        logger->error_lines[logger->nb_errors] = yylineno;
        logger->error_contexts[logger->nb_errors] = strdup(context);
        logger->nb_errors++;
        free(context);
    } else {
        fprintf(stderr, "Error log full: unable to log another message (limit : %d\n", MAX_ERR_LOGS);
    }
}

//
// Fonctions utilitaires pour récupérer et nettoyer la ligne contenant l'erreur
//
char* get_line_from_file(const char* filename) {
    if (yylineno <= 0) return NULL;

    FILE* file = fopen(filename, "r");
    if (!file) return NULL;

    size_t buffer_size = 256;
    char* buffer = malloc(buffer_size);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    int current_line = 1;
    while (getline(&buffer, &buffer_size, file) != -1) {
        if (current_line == yylineno) {
            fclose(file);
            trim_leading_spaces(buffer);
            return buffer;
        }
        current_line++;
    }

    fclose(file);
    free(buffer);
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

//
// Fonction pour afficher les erreurs
//
void print_logged_errors() {
    for (int i = 0; i < logger->nb_errors; i++) {
        fprintf(stderr, "Error in file %s at line %d: %s\n",
            logger->filename,
            logger->error_lines[i],
            logger->errors[i]);
        fprintf(stderr, "    > %s\n", logger->error_contexts[i]);
    }
}