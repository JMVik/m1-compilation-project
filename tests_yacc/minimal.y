%{
    #include <stdio.h>
    #include "mips.h"
    #include "symtab.h"
    #include "error_logger.h"
    #include "lexer.h"
    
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

    struct expr {
        enum type { GINT, GFLOAT, GVAR } type;
        union {
            int ival;
            float fval;
            char* sval;
        } value;
    } expr;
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
      ID {
        if (symtab_add_sym($1, SINT)){
          mips_add_data($1, ".word", "0");
        }
      }
    | ID '=' E {
        char buffer[64] = {0};
        if ($3.type == GINT) {
            if (symtab_add_sym($1, SINT)){
              snprintf(buffer, 64, "%d", $3.value.ival);
              mips_add_data($1, ".word", buffer);
            }
        } else if ($3.type == GFLOAT) {
            if (symtab_add_sym($1, SFLOAT)){
              snprintf(buffer, 64, "%0.2f", $3.value.fval);
              mips_add_data($1, ".float", buffer);
            }
        }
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
        sym* entry = symtab_get_sym($1);
        if (entry == NULL){
          add_sym_error_log("Symbol '%s' doesn't exist.", $1);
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
          add_sym_error_log("Symbol '%s' doesn't exist.", $3);
        } else {
          mips_print_var(entry);
        }
      }
    ;

E: 
      ID {
        sym* entry = symtab_get_sym($1);
        if (entry == NULL) {
          add_sym_error_log("Symbol '%s' doesn't exist.", $1);
        } else {
          $$.type = GVAR;
          $$.value.sval = $1;
        }
      }
    |
      TINT {
        $$.type = GINT;
        $$.value.ival = $1;
      }
    | TFLOAT {
        $$.type = GFLOAT;
        $$.value.fval = $1;
      }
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
