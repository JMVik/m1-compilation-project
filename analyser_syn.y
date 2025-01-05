%{
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "src/symtab.h"
    #include "src/actions.h"
    #include "src/intermediate.h"
    
    #define YYDEBUG 1
    extern FILE* yyin;
    extern int yylex();
    extern int yyerror();
%}

%union {
    char* sval;
    int ival;
    float fval;
    cmp_type cmp;
    op_type op;
}

%token KWPROG KWDEF KWLOC KWREC KWDOM KWPRINTSTR KWPRINT KWREAD KWPIN KWPOUT KWPINOUT KWIN KWRANGE
%token Main 
%token TOP_ASSIGN
%token TCMP
%token <sval> ID STRING
%token <ival> TINT
%token <fval> TFLOAT
%type <sval> CALL ARRAYREF

%right '='
%left '+' '-'
%left '*' '/' '%'
%right UMINUS

%%
PROG:
    KWPROG ID '{' LFONC KWDEF Main
    '{' LOC DOM REC '}' '}'
    ;

LFONC:
      LFONC FONC 
    | /* ε */
    ;

FONC:
    KWDEF ID { declare_function($2); }
    '{' ARGS
    LOC DOM
    REC '}'
    ;

ARGS:
      '[' SECTIONARGS LARGS ']' 
    | '[' ']'
    ;

SECTIONARGS:
      KWPIN ARGLIST
    | KWPOUT ARGLIST
    | KWPINOUT ARGLIST
    ;

LARGS:
      LARGS ';' SECTIONARGS 
    | /* ε */
    ;

ARGLIST:
      ARGLIST ',' ELTARG
    | ELTARG
    ;

ELTARG:
    ID
    ;

DOM:
      KWDOM DOMLIST
    | KWDOM 
    | /* ε */
    ;

DOMLIST:
      DOMLIST ',' D
    | D
    ;

D:
    ID KWIN '[' E KWRANGE E ']'
    ;

LOC:
      KWLOC LDECL 
    | KWLOC 
    | /* ε */
    ;

LDECL:
      LDECL ',' DECL 
    | DECL
    ;

DECL:
      ID        { handle_decl($1); }
    | ID '=' E
    ;

REC:
    KWREC BLOCKINST
    ;

BLOCKINST:
      '{' LISTEI '}' 
    | I
    ;

LISTEI:
      LISTEI ';' I | I
    ;

I:
      COND
    | ID OP_ASSIGN E
    | ARRAYREF OP_ASSIGN E
    | KWPRINTSTR '(' STRING ')' { printstr($3); }
    | KWPRINT '(' ID ')'        { printid($3); }
    | KWPRINT '(' CALL ')'
    | KWPRINT '(' ARRAYREF ')'
    | KWREAD '(' ID ')'
    | CALL
    ;

CALL:
      ID '(' LCALL ')'
    | ID '(' ')'
    ;

LCALL:
      LCALL ',' CALL 
    | LCALL ',' PRECINST 
    | CALL 
    | PRECINST 
    ;

PRECINST:
    '%' TINT
    ;

ARRAYREF:
    ID '[' ELIST ']'
    ;

ELIST:
      ELIST ',' E
    | E
    ;

OP_ASSIGN:
      '='
    | TOP_ASSIGN
    ;

E:
      E '+' T
    | E '-' T
    | '-' E %prec UMINUS
    | T
    ;

T:
      T '*' F
    | T '/' F
    | T '%' F
    | F
    ;

F:
      '(' E ')'
    |  ID
    | TINT
    | TFLOAT
    ;

COND:
    E TCMP E
    '?' B
    ':' B
    ;

B: 
      BLOCKINST 
    | /* ε */
    ;
%%

int main(int argc, char** argv) {
    #if YYDEBUG
        yydebug = 0;
    #endif

    if (argc > 2) {
        fprintf(stderr, "Usage: ./%s [file_in]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    yyin = argc > 1 ? fopen(argv[1], "r") : stdin;

    symtab_init();

    yyparse();

    generate_mips("output.s");

    code_print(current_code);
    symtab_print();
    symtab_free();
    
    if (argc > 1) {
        fclose(yyin);
    }
}

int yyerror(char* s) {
    extern char* yytext;
    char buffer[256];
    
    if (strcmp(s, "syntax error") == 0) {
        if (yytext[0] == '\0') {
            snprintf(buffer, sizeof(buffer), 
                "Erreur de syntaxe : fin de fichier inattendue");
        } else if (yytext[0] == '"') {
            snprintf(buffer, sizeof(buffer), 
                "Erreur de syntaxe : chaîne de caractères non terminée");
        } else if (strchr("{}[](),;=+-*/%", yytext[0])) {
            snprintf(buffer, sizeof(buffer), 
                "Erreur de syntaxe : symbole inattendu '%s'", yytext);
        } else {
            snprintf(buffer, sizeof(buffer), 
                "Erreur de syntaxe près de '%s'", yytext);
        }
    } else if (strstr(s, "syntax error, expecting") == s) {
        snprintf(buffer, sizeof(buffer),
            "Erreur de syntaxe : '%s' attendu mais trouvé '%s'", s + 23, yytext);
    } else {
        snprintf(buffer, sizeof(buffer), "Erreur de syntaxe : %s", s);
    }
    
    fprintf(stderr, "%s\n", buffer);
    return 0;
}
