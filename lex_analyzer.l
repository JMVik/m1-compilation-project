%option noyywrap
%{
    #ifdef TEST
        #include "../../symbtab.h"
        #include "yystype.h"
        YYSTYPE yylval;
    #else
        #include "symbtab.h"
        // Ici on incluera ce qu'il faut pour le yacc
    #endif

    SymbTab st = { .ind = -1 };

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

    // Fonction sur la recherche de l'équivalent dans les enums
    int find_token_for_word(WordToken *table, int table_word_count, char *text) {
        for (int i = 0; i < table_word_count; i++) {
            if (strcmp(table[i].word, text) == 0) {
                return table[i].token;
            }
        }
        return -1;
    }
    
    // Fonction qui identifie si la chaine de caractères est un identifiant ou un mot clé
    int find_word_type(char *text){
        int token = find_token_for_word(keywords, keyword_count, text);
        if (token != -1){
            yylval.ival = token;
            return KEYWORD; // Keyword case
        }
        else {
            return find_index_for_identifier(text); // Identifier case
        }
    }

    // Merci hugo pour le commentaire
%}

ID      [a-zA-Z_][a-zA-Z0-9_]*
NUM     [0-9]+
FLOAT   [0-9]+(\.[0-9]+)?
COMMENT "/*"([^*]|\*+[^/])*"*/"
STRING \"[^"]*\"
NONALPHASYMBOL "+"|"-"|"*"|"/"|"+="|"-="|"*="|"/="|"%"|"<"|">"|"=="|"="|"("|")"|"{"|"}"|"["|"]"|";"|","|"\""|":"|"?"|".."

%%

{ID}                {return find_word_type(yytext);}
{NUM}               {yylval.ival=atoi(yytext); return ENTIER;}
{FLOAT}             {yylval.fval=atof(yytext); return FLOAT;}
{COMMENT}           ;
{STRING}            {yylval.sval=strdup(yytext); return STRING;}
{NONALPHASYMBOL}    {yylval.ival=find_token_for_word(symbols, symbol_count, yytext); return SYMBOL;}

[ \t\n]+            ;
.                   ;

%%