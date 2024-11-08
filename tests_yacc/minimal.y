%{
    #include <stdio.h>
    #include "mips.h"
    
    #define YYDEBUG 1
    extern FILE* yyin;
    extern int yylex();
    extern int yyerror();

    mips_output* output = NULL;
    int strcounter = 0;
%}

%union {
    char* sval;
}

%token <sval> ID CHAINE
%token KWPROG KWDEF KWREC KWPRINTSTR
%token Main 

%%
PROG : 
    KWPROG ID '{' KWDEF Main '{' REC '}' '}'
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
      KWPRINTSTR '(' CHAINE ')' { 
        //printf("Chaine à print %s\n", $3);
        char str[32];
        sprintf(str, "chaine%d", strcounter++);
        mips_add_data(output, str, ".asciiz", $3);
        mips_print_str(output, str);
      }
    ;
%%

int main(int argc, char** argv) {
    #if YYDEBUG
        yydebug = 0;
    #endif
    yyin = argc > 1 ? fopen(argv[1], "r") : stdin;
    output = mips_create_output();
    yyparse();
    mips_write_to_file(output, "output.s");
    mips_free(output);
}

int yyerror(char* s) {
    printf("Error : %s\n", s);
    return 0;
}
