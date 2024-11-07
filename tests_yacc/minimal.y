%{
    #include <stdio.h>
    
    #define YYDEBUG 1
    extern FILE* yyin;
    extern int yylex();
    extern int yyerror();
%}

%union {
    char* sval;
}

%token <sval> ID CHAINE
%token KWPROG KWDEF KWREC KWPRINTSTR
%token Main 

%%
PROG : 
    KWPROG ID '{' KWDEF Main '{' REC '}' '}' { printf("ID du programme: %s\n", $2); }
    ;

REC : 
    KWREC BLOCKINST
    ;

BLOCKINST : 
      '{' LISTEI '}' 
    | I
    ;

LISTEI : 
      LISTEI ';' I | I
    ;

I :
      KWPRINTSTR '(' CHAINE ')' { printf("La chaine à printstr est %s\n", $3); }
    ;
%%

int main(int argc, char** argv) {
    #if YYDEBUG
        yydebug = 0;
    #endif
    yyin = argc > 1 ? fopen(argv[1], "r") : stdin;
    yyparse();
}

int yyerror(char* s) {
    printf("Error : %s\n", s);
    return 0;
}
