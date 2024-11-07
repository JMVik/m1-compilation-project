%option noyywrap

%{
    #ifdef TEST
        #include "../../yystype.h"
        #include "../../symbtab.h"
        #include "../../wordtoken.h"
        YYSTYPE yylval;
    #else
        #include "yystype.h"
        #include "y.tab.h"
        #include "symbtab.h"
        #include "wordtoken.h"
    #endif

    SymbTab st = { .ind = -1 };
    
    // Fonction qui identifie si la chaine de caractères est un identifiant ou un mot clé
    int find_word_type(char *text) {
        int token = find_token_for_word(keywords, keyword_count, text);
        if (token != -1) {
            yylval.ival = token;
            return KEYWORD;
        }
        else {
            return find_index_for_identifier(text);
        }
    }
%}

ID      [a-zA-Z0-9_]*[a-zA-Z_][a-zA-Z0-9_]*
NUM     [0-9]+
FLOAT   [0-9]+(\.[0-9]+)?
COMMENT "/*"([^*]|\*+[^/])*"*/"
STRING \"[^"]*\"
NONALPHASYMBOL "+"|"-"|"*"|"/"|"+="|"-="|"*="|"/="|"%"|"<"|">"|"=="|"="|"("|")"|"{"|"}"|"["|"]"|";"|","|"\""|":"|"?"|".."

%%

{ID}                { return find_word_type(yytext); }
{NUM}               { yylval.ival = atoi(yytext); return ENTIER; }
{FLOAT}             { yylval.fval = atof(yytext); return FLOAT; }
{COMMENT}           ; 
{STRING}            { yylval.sval = strdup(yytext); return STRING; }
{NONALPHASYMBOL}    { yylval.ival = find_token_for_word(symbols, symbol_count, yytext); return SYMBOL; }

[ \t\n]+            ;
.                   ;

%%