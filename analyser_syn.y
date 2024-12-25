%{
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "src/types.h"
    #include "src/mips.h"
    #include "src/symtab.h"
    #include "src/error_logger.h"
    #include "src/lexer.h"
    #include "src/actions.h"
    
    #define YYDEBUG 1
    extern FILE* yyin;
    extern int yylex();
    extern int yyerror();

    arglist tmp_arglist = {0};
%}

%union {
    char* sval;
    int ival;
    float fval;
    char* op;
    expr expr;
}

%token <sval> ID STRING
%token KWPROG KWDEF KWLOC KWREC KWPRINTSTR KWPRINT KWPIN KWPOUT KWPINOUT
%token <ival> TINT
%token <fval> TFLOAT
%token Main 
%type <expr> E T F ELTARG
%type <op> OP

%right '='
%left '+' '-'
%left '*' '/' '%'
%right UMINUS

%%
PROG : 
    KWPROG ID '{' LFONC KWDEF Main {
      begin_function_declaration("Main");
    } '{' LOC REC '}' {
      end_function_declaration();
    } '}'
    ;

LFONC : 
      LFONC FONC 
    | /* epsilon */ {  }
    ;

FONC : 
    KWDEF ID { begin_function_declaration($2); } 
    '{' ARGS { declare_function_arguments(); }
    LOC REC '}' { end_function_declaration(); }
    ;

ARGS : 
      '[' SECTIONARGS LARGS ']' 
    ;

SECTIONARGS : 
      KWPIN ARGLIST { function_define_arguments(&tmp_arglist, ARGS_IN); }
    | KWPOUT ARGLIST { function_define_arguments(&tmp_arglist, ARGS_OUT); }
    | KWPINOUT ARGLIST { function_define_arguments(&tmp_arglist, ARGS_INOUT); }
    ;

LARGS : 
      LARGS ';' SECTIONARGS 
    | /* epsilon */
    ;

ARGLIST :
      ARGLIST ',' ELTARG { add_to_arglist(&tmp_arglist, &$3); }
    | ELTARG { add_to_arglist(&tmp_arglist, &$1); }
    ;

ELTARG : 
    ID { $$.type = VT_INT; $$.value.sval = $1; }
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
      ID { declare_symbol($1, VT_INT, NULL); }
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
      ID OP E { handle_operation($1, $2, &$3); }
    | KWPRINTSTR '(' STRING ')' { printstr($3); }
    | KWPRINT '(' ID ')' { printid($3); }
    | KWPRINT '(' CALL ')' 
    | ID { handle_func_call($1); }
    ;

CALL: 
    ID '(' LCALL ')'
    ;

LCALL:
      LCALL ',' CALL 
    | LCALL ',' PRECINST 
    | CALL 
    | PRECINST 
    | ID
    ;

PRECINST: 
    '%' TINT
    ;

OP :  
      '+' { $$ = "+"; }
    | '-' { $$ = "-"; }
    | '*' { $$ = "*"; }
    | '/' { $$ = "/"; }
    | '=' { $$ = "="; }

E : 
      E '+' T { expr* res = compute_operation($1, "+", $3); if (res) { $$ = *res; free(res); } }
    | E '-' T { expr* res = compute_operation($1, "-", $3); if (res) { $$ = *res; free(res); } }
    | '-' E %prec UMINUS { expr* res = handle_unary_minus($2); if (res) { $$ = *res; free(res); } }
    | T { $$ = $1; }
    ;

T : 
      T '*' F { expr* res = compute_operation($1, "*", $3); if (res) { $$ = *res; free(res); } }
    | T '/' F { expr* res = compute_operation($1, "/", $3); if (res) { $$ = *res; free(res); } }
    | T '%' F { expr* res = compute_operation($1, "%", $3); if (res) { $$ = *res; free(res); } }
    | F { $$ = $1; }
    ;

F: 
      '(' E ')' { $$ = $2; }
    |  ID { $$ = get_symbol_var($1); }
    | TINT { $$.type = VT_INT; $$.value.ival = $1; }
    | TFLOAT { $$.type = VT_FLOAT; $$.value.fval = $1; }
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
