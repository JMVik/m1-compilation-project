#ifndef WORDTOKEN_H
#define WORDTOKEN_H

typedef enum {
    PROG=1,
    DEF,
    IN,
    OUT,
    INOUT,
    LOC,
    DOM,
    REC,
    READ,
    PRINT,
    PRINTSTR
} KEYWORDENUM;

typedef enum {
    PLUS=20,
    MINUS,
    MULT,
    DIV,
    PLUSEQUAL,
    MINUSEQUAL,
    MULTEQUAL,
    DIVEQUAL,
    MODULO,
    LT,
    GT,
    EQUAL,
    SIMPLE_EQUAL,
    LEFT_PARENTHESIS,
    RIGHT_PARENTHESIS,
    LEFT_BRACKET,
    RIGHT_BRACKET,
    LEFT_BRACE,
    RIGHT_BRACE,
    COMMA,
    COLON,
    SEMI_COLON,
    DOUBLE_QUOTE,
    QUESTION_MARK,
    DOUBLE_POINT
} SYMBOLENUM;

typedef struct {
    char *word;
    int token;
} WordToken;

extern WordToken keywords[];
extern int keyword_count;
extern WordToken symbols[];
extern int symbol_count;

int find_token_for_word(WordToken *table, int table_word_count, char *text);
char* find_word(WordToken *table, int table_word_count, int index);

#endif