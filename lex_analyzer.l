%option noyywrap
%{
    typedef struct {
        int ind;
        char* tab[100];
    } SymbTab;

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
    } KEYWORD;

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
    } SYMBOL;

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

    // Fonctions sur la recherche/sauvegarde des identifiants
    int add_identifier(char *text){
        st.ind++;
        st.tab[st.ind] = strdup(text);
        return st.ind;
    }

    int find_index_for_identifier(char *text){
        for(int i=0; i < st.ind + 1; i++){
            if (strcmp(st.tab[i], text) == 0){
                return i;
            }
        }
        return add_identifier(text);
    }

    // TEMP: Fonctions pour afficher le retour dans la console
    void print_keyword(int token, char *text){
        printf("Token %d \t[keyword]\t\t\t\"%s\"\n", token, text);
    }

    void print_constant(int token, char *text){
        printf("Token %d \t[constant]\t\t\t%s\n", token, text);
    }

    void print_identifier(int token, char *text){
        int index = find_index_for_identifier(text);
        printf("Token %d \t[identifier]\t\t\tindex : %d\t=>\t\"%s\"\n", token, index, text);
    }
    
    // Fonction qui identifie si la chaine de caractères est un identifiant ou un mot clé
    void find_word_type(char *text){
        int token = find_token_for_word(keywords, keyword_count, text);
        if (token != -1){
            print_keyword(token, text);
        }
        else {
            print_identifier(100, text);
        }
    }

    // TEMP: Fonctions sur la table des symboles
    void print_symbol(char *text){
        int token = find_token_for_word(symbols, symbol_count, text);
        printf("Token %d \t[non-alphanumeric symbol]\t\"%s\"\n", token, text);
    }

    void initiate_symbtab(){
        add_identifier("Main");
    }

    void print_symbtab(){
        printf("\n");
        printf("\t\t SYMBOL TABLE (%d symbol(s))\t\n", st.ind + 1);
        printf("\t-------------------------------------------------\n");
        printf("\t|     index\t|\tsymbol\t\t\t|\n");
        printf("\t-------------------------------------------------\n");
        for(int i = 0; i < st.ind + 1; i++){
            printf("\t|\t%d\t|\t%s\t\t", i, st.tab[i]);
            if (strlen(st.tab[i]) < 8){
                printf("\t");
            }
            printf("|\n");
        }
        printf("\t-------------------------------------------------\n");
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

{ID}                {find_word_type(yytext);}
{NUM}               {print_constant(200, yytext);}
{FLOAT}             {print_constant(201, yytext);}
{COMMENT}           {printf("Token 400 \t[comment]\t\t\t\"%s\"\n", yytext);}
{STRING}            {printf("Token 500 \t[string]\t\t\t\"%s\"\n", yytext);}
{NONALPHASYMBOL}    {print_symbol(yytext);}

[ \t\n]+            ;
.                   { printf("Unknown character: %s\n", yytext); }

%%

int main(int argc, char **argv) {
    initiate_symbtab();
    yylex();
    print_symbtab();
    return 0;
}