%{
    #include <stdio.h>
    #include "symbtab.h"
    #include "wordtoken.h"
    #include "yystype.h"

    extern int yylex();
    extern int yyerror();
%}

%%
    S : /* epsilon */
    ;
%%

int main(int argc, char** argv) {
    yyparse();
}

int yyerror(char* s) {
    printf("Error : %s\n", s);
    return 0;
}
