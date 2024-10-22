#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../../symbtab.h"
#include "../../yystype.h"
#include "../../wordtoken.h"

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
            printf("%d\n", yylval.ival);
            break;
        case FLOAT: // Float
            printf("%f\n", yylval.fval);
            break;
        case IDENTIFIER: // Identifier
            printf("%s\n", find_identifier(yylval.ival));
            break;
        case KEYWORD: // Keyword
            printf("%s\n", find_word(keywords, keyword_count, yylval.ival));
            break;
        case SYMBOL: // Non alphanumeric symbol
            printf("%s\n", find_word(symbols, symbol_count, yylval.ival));
            break;
        case STRING: // String
            printf("%s\n", yylval.sval);
            break;
        default:
            printf("Unknown token: %d\n", token);
            break;
        }
    }

    print_symbtab();

    return 0;
}