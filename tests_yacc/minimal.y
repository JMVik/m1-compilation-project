%{
    #include <stdio.h>
    #include "mips.h"
    #include "symtab.h"
    
    #define YYDEBUG 1
    extern FILE* yyin;
    extern int yylex();
    extern int yyerror();

    mips_output* output = NULL;
    int str_counter = 1;
    symtab st = {0};
%}

%union {
    char* sval;
    int ival;
}

%token <sval> ID CHAINE
%token KWPROG KWDEF KWLOC KWREC KWPRINTSTR KWPRINT
%token <ival> TENTIER
%token Main 
%type <ival> E

%%
PROG : 
    KWPROG ID '{' KWDEF Main '{' LOC REC '}' '}'
    ;

LOC :
      KWLOC LDECL 
    | KWLOC 
    | /* epsilon */
    ;

LDECL: 
      LDECL ',' DECL 
    | DECL
    ;

DECL: 
      ID {
        // TODO: vérifier l'unicité du symbole
        add_sym(&st, $1);
        mips_add_data(output, $1, ".word", "0");
      }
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
      ID '=' E {
        // TODO: vérifier l'existence du symbole
        sym* entry = get_sym(&st, $1);
        mips_assign_var(output, entry, $3);
      }
    | KWPRINTSTR '(' CHAINE ')' { 
        char str[32];
        sprintf(str, "chaine%d", str_counter++);
        mips_add_data(output, str, ".asciiz", $3);
        mips_print_str(output, str);
      }
    | KWPRINT '(' ID ')' { 
        sym* entry = get_sym(&st, $3);
        mips_print_var(output, entry);
      }
    ;

E: 
      TENTIER {
        $$ = $1;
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
