%{
    #include <stdio.h>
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

    int str_counter = 1;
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
      ID '=' E {
        sym* entry = symtab_get_sym($1);
        if (entry == NULL){
          error_logger_add(sym_not_exist_str, $1);
        } else if ($3.type == GVAR) {
          sym* entry_src = symtab_get_sym($3.value.sval);
          mips_assign_var_from_var(entry, entry_src);
        } else if ($3.type == GINT) {
          mips_assign_var_i(entry, $3.value.ival);
        } else if ($3.type == GFLOAT) {
          mips_assign_var_f(entry, $3.value.fval);
        }
      }
    | KWPRINTSTR '(' STRING ')' { 
        char str[32];
        sprintf(str, "str%d", str_counter++);
        mips_add_data(str, ".asciiz", $3);
        mips_print_str(str);
      }
    | KWPRINT '(' ID ')' { 
        sym* entry = symtab_get_sym($3);
        if (entry == NULL){
          error_logger_add(sym_not_exist_str, $3);
        } else {
          mips_print_var(entry);
        }
      }
    ;

E: 
      ID {
        sym* sym = symtab_get_sym($1);
        if (!sym) {
          error_logger_add(sym_not_exist_str, $1);
        } else {
          $$.type = GVAR;
          $$.value.sval = sym->sym;
        }
      }
    | TINT { $$.type = GINT; $$.value.ival = $1; }
    | TFLOAT { $$.type = GFLOAT; $$.value.fval = $1; }
    ;
%%

int main(int argc, char** argv) {
    #if YYDEBUG
        yydebug = 0;
    #endif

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
    
    symtab_free();
    mips_free();
    error_logger_free();
}

int yyerror(char* s) {
    printf("Error : %s\n", s);
    return 0;
}
