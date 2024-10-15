#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../../symbtab.h"
#include "yystype.h"

extern int yylex();
extern FILE *yyin;

int main(int argc, char **argv) {
    if (argc == 2){
        yyin = fopen(argv[1], "r");
        if (!yyin){
            perror("Unable to open file");
            return 1;
        }
    }

    initiate_symbtab();

    int token;
    while ((token = yylex()) != 0){
        switch (token)
        {
        case ENTIER: // Int
            printf("Token: %d, Integer: %d\n", token, yylval.ival);
            break;
        case FLOAT: // Float
            printf("Token: %d, Float: %f\n", token, yylval.fval);
            break;
        case IDENTIFIER: // Identifier
            printf("Token: %d, Integer: %d\n", token, yylval.ival);
            break;
        case KEYWORD: // Keyword
            printf("Token: %d, Integer: %d\n", token, yylval.ival);
            break;
        case SYMBOL: // Non alphanumeric symbol
            printf("Token: %d, Integer: %d\n", token, yylval.ival);
            break;
        case STRING: // String
            printf("Token: %d, String: %s\n", token, yylval.sval);
            break;
        default:
            printf("Unknown token: %d\n", token);
            break;
        }
    }

    print_symbtab();

    return 0;
}