#include <string.h>
#include "wordtoken.h"

WordToken keywords[] = {
    {"prog", PROG},
    {"def", DEF},
    {"in", IN},
    {"out", OUT},
    {"inout", INOUT},
    {"Loc", LOC},
    {"Dom", DOM},
    {"Rec", REC},
    {"read", READ},
    {"print", PRINT},
    {"printstr", PRINTSTR}
};

WordToken symbols[] = {
    {"+", PLUS},
    {"-", MINUS},
    {"*", MULT},
    {"/", DIV},
    {"+=", PLUSEQUAL},
    {"-=", MINUSEQUAL},
    {"*=", MULTEQUAL},
    {"/=", DIVEQUAL},
    {"%", MODULO},
    {"<", LT},
    {">", GT},
    {"==", EQUAL},
    {"=", SIMPLE_EQUAL},
    {"(", LEFT_PARENTHESIS},
    {")", RIGHT_PARENTHESIS},
    {"[", LEFT_BRACKET},
    {"]", RIGHT_BRACKET},
    {"{", LEFT_BRACE},
    {"}", RIGHT_BRACE},
    {",", COMMA},
    {":", COLON},
    {";", SEMI_COLON},
    {"\"", DOUBLE_QUOTE},
    {"?", QUESTION_MARK},
    {"..", DOUBLE_POINT},
};

int keyword_count = sizeof(keywords) / sizeof(WordToken);
int symbol_count = sizeof(symbols) / sizeof(WordToken);

int find_token_for_word(WordToken *table, int table_word_count, char *text) {
        for (int i = 0; i < table_word_count; i++) {
            if (strcmp(table[i].word, text) == 0) {
                return table[i].token;
            }
        }
        return -1;
    }

char* find_word(WordToken *table, int table_word_count, int index) {
    for (int i = 0; i < table_word_count; i++) {
        if (table[i].token == index) {
            return table[i].word;
        }
    }
    return "Unknown";
}