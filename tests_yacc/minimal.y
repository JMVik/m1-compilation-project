%{
    #include <stdio.h>
    #include <stdlib.h>
    #include "types.h"
    #include "mips.h"
    #include "symtab.h"
    #include "error_logger.h"
    #include "lexer.h"
    #include "actions.h"
    
    #define YYDEBUG 1
    extern FILE* yyin;
    extern int yylex();
    extern int yyerror();
%}

%union {
    char* sval;
    int ival;
    float fval;
    expr expr;
}

%token <sval> ID STRING
%token KWPROG KWDEF KWLOC KWREC KWPRINTSTR KWPRINT
%token <ival> TINT
%token <fval> TFLOAT
%token Main 
%type <expr> E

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
      ID { declare_symbol($1, SINT, NULL); }
    | ID '=' E { declare_symbol($1, $3.type, &$3); }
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
      ID '=' E { handle_assignment($1, &$3); }
    | KWPRINTSTR '(' STRING ')' { printstr($3); }
    | KWPRINT '(' ID ')' { printid($3); }
    ;

E: 
      ID { $$ = get_symbol($1); }
    | TINT { $$.type = GINT; $$.value.ival = $1; }
    | TFLOAT { $$.type = GFLOAT; $$.value.fval = $1; }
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
    mips_create_output();
    error_logger_init(argv[1]);

    yyparse();

    if (logger->nb_errors != 0) {
      print_logged_errors();
    } else {
      mips_write_to_file("output.s");
    }
    
    if (argc > 1) {
      fclose(yyin);
    }

    symtab_free();
    mips_free();
    error_logger_free();
}

int yyerror(char* s) {
    error_logger_add("Parser error : %s", s);
    return 0;
}
