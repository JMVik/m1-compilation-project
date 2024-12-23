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
%}

%union {
    char* sval;
    int ival;
    float fval;
    char* op;
    expr expr;
}

%token <sval> ID STRING
%token KWPROG KWDEF KWLOC KWREC KWPRINTSTR KWPRINT
%token <ival> TINT
%token <fval> TFLOAT
%token Main 
%type <expr> E T F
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
    KWDEF ID {
        begin_function_declaration($2);
    } '{' LOC REC '}' {
        end_function_declaration();
    }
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
      ID OP E { handle_operation($1, $2, &$3); }
    | KWPRINTSTR '(' STRING ')' { printstr($3); }
    | KWPRINT '(' ID ')' { printid($3); }
    | CALL
    ;

CALL : 
      ID // Appel de fonction donc il faut vérifier que la fonction existe
    ;

OP :  
      '+' { $$ = strdup("+"); }
    | '-' { $$ = strdup("-"); }
    | '*' { $$ = strdup("*"); }
    | '/' { $$ = strdup("/"); }
    | '=' { $$ = strdup("="); }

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
    |  ID { $$ = get_symbol($1); }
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
