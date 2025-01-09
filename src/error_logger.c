
#include "error_logger.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>

#include "lexer.h"

#define NO_CONTEXT "No context"

error_logger_list *logger = NULL;

static char *get_line_from_file(const char *filename, int line_number);
static void trim_leading_spaces(char *line);

void error_logger_init(const char *filename)
{
    logger = malloc(sizeof(error_logger_list));
    if (logger == NULL)
    {
        fprintf(stderr, "ERROR_LOGGER : Failed to allocate memory for error logger.\n");
        exit(EXIT_FAILURE);
    }
    logger->errors = malloc(sizeof(error_logger) * MAX_ERR_LOGS);
    if (logger->errors == NULL)
    {
        fprintf(stderr, "ERROR_LOGGER : Failed to allocate memory for errors array.\n");
        free(logger);
        exit(EXIT_FAILURE);
    }

    logger->nb_errors = 0;
    logger->max_errors = MAX_ERR_LOGS;
    logger->filename = strdup(filename);
    if (logger->filename == NULL)
    {
        fprintf(stderr, "ERROR_LOGGER : Failed to allocate memory for filename.\n");
        free(logger->errors);
        free(logger);
        exit(EXIT_FAILURE);
    }
}

void error_logger_free(void)
{
    if (logger == NULL)
        return;

    for (int i = 0; i < logger->nb_errors; i++)
    {
        free(logger->errors[i].error_message);
        free(logger->errors[i].error_context);
    }
    free(logger->errors);
    free(logger->filename);
    free(logger);
}

void error_logger_add(const char *format, ...)
{
    if (logger->nb_errors < logger->max_errors)
    {
        va_list args;
        va_start(args, format);
        char error_msg[512];
        vsnprintf(error_msg, sizeof(error_msg), format, args);
        va_end(args);

        char *context = get_line_from_file(logger->filename, 0);

        error_logger *current_error = &logger->errors[logger->nb_errors];
        current_error->error_message = strdup(error_msg);
        current_error->error_line = yylineno;
        current_error->error_context = strdup(context);
        current_error->isError = true;
        logger->nb_errors++;
        if (strcmp(NO_CONTEXT, context) != 0)
            free(context);
    }
    else
        fprintf(stderr, "ERROR_LOGGER : Error log full: unable to log another message (limit : %d)\n", MAX_ERR_LOGS);
}

void error_logger_add_with_line(const char *format, const int line_number, ...)
{
    if (logger->nb_errors < logger->max_errors)
    {
        va_list args;
        va_start(args, line_number);
        char error_msg[512];
        vsnprintf(error_msg, sizeof(error_msg), format, args);
        va_end(args);

        char *context = get_line_from_file(logger->filename, line_number);

        error_logger *current_error = &logger->errors[logger->nb_errors];
        current_error->error_message = strdup(error_msg);
        current_error->error_line = line_number;
        current_error->error_context = strdup(context);
        current_error->isError = true;
        logger->nb_errors++;
        free(context);
    }
    else
        fprintf(stderr, "ERROR_LOGGER : Error log full: unable to log another message (limit : %d)\n", MAX_ERR_LOGS);
}

void warning_logger_add(const char *format, ...)
{
    if (logger->nb_errors < logger->max_errors)
    {
        va_list args;
        va_start(args, format);
        char error_msg[512];
        vsnprintf(error_msg, sizeof(error_msg), format, args);
        va_end(args);

        char *context = get_line_from_file(logger->filename, 0);

        error_logger *current_error = &logger->errors[logger->nb_errors];
        current_error->error_message = strdup(error_msg);
        current_error->error_line = yylineno;
        current_error->error_context = strdup(context);
        current_error->isError = false;
        if (strcmp(NO_CONTEXT, context) != 0)
            free(context);
    }
    else
        fprintf(stderr, "ERROR_LOGGER : Error log full: unable to log another message (limit : %d)\n", MAX_ERR_LOGS);
}

bool check_errors(void)
{
    for (int i = 0; i < logger->nb_errors; i++)
    {
        if (logger->errors[i].isError)
            return true;
    }
    return false;
}

void print_logged_errors(void)
{
    fprintf(stderr, "Total number of errors in %s : %d\n", logger->filename, logger->nb_errors);
    for (int i = 0; i < logger->nb_errors; i++)
    {
        const error_logger current_error = logger->errors[i];
        if (current_error.isError)
        {
            fprintf(stderr, RED "Error" NC " in file " BLUE "%s" NC " at line %d: " RED "%s" NC "\n",
                    logger->filename,
                    current_error.error_line,
                    current_error.error_message);
        }
        else
        {
            fprintf(stderr, YELLOW "Warning" NC " in file " BLUE "%s" NC " at line %d: " YELLOW "%s" NC "\n",
                    logger->filename,
                    current_error.error_line,
                    current_error.error_message);
        }
        fprintf(stderr, "    > %s\n", current_error.error_context);
    }
}

char *get_line_from_file(const char *filename, const int line_number)
{
    const int line_to_get = (line_number > 0) ? line_number : yylineno;
    if (line_to_get <= 0)
        return NULL;

    FILE *file = fopen(filename, "r");
    if (file == NULL)
        return NULL;

    const int buffer_size = 256;
    char *buffer = malloc(buffer_size);
    if (buffer == NULL)
    {
        fclose(file);
        return NULL;
    }

    int current_line = 1;
    while (fgets(buffer, buffer_size, file))
    {
        if (current_line == line_to_get)
        {
            fclose(file);
            trim_leading_spaces(buffer);
            return buffer;
        }
        current_line++;
    }

    fclose(file);
    free(buffer);
    return NO_CONTEXT;
}

void trim_leading_spaces(char *line)
{
    const char *start = line;
    while (isspace(*start))
        start++;
    if (start != line)
        memmove(line, start, strlen(start) + 1);
}