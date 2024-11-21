%{
    #include <stdio.h>
    #include "mips.h"
    #include "symtab.h"
    #include "error_logger.h"
    
    #define YYDEBUG 1
    extern FILE* yyin;
    extern int yylex();
    extern int yyerror();
    extern int yylineno;

    mips_output* output = NULL;
    int str_counter = 1;
    symtab st = {0};

    error_logger logger;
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
        if (symtab_add_sym(&st, $1, SINT, &logger, yylineno)){
          mips_add_data(output, $1, ".word", "0");
        }
      }
    | ID '=' E {
        char buffer[64] = {0};
        if ($3.type == GINT) {
            if (symtab_add_sym(&st, $1, SINT, &logger, yylineno)){
              snprintf(buffer, 64, "%d", $3.value.ival);
              mips_add_data(output, $1, ".word", buffer);
            }
        } else if ($3.type == GFLOAT) {
            if (symtab_add_sym(&st, $1, SFLOAT, &logger, yylineno)){
              snprintf(buffer, 64, "%0.2f", $3.value.fval);
              mips_add_data(output, $1, ".float", buffer);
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
        sym* entry = symtab_get_sym(&st, $1);
        if (entry == NULL){
          add_not_existing_sym_log($1, &logger, yylineno);
        } else if ($3.type == GVAR) {
          sym* entry_src = symtab_get_sym(&st, $3.value.sval);
          mips_assign_var_from_var(output, entry, entry_src);
        } else if ($3.type == GINT) {
          mips_assign_var_i(output, entry, $3.value.ival);
        } else if ($3.type == GFLOAT) {
          mips_assign_var_f(output, entry, $3.value.fval);
        }
      }
    | KWPRINTSTR '(' STRING ')' { 
        char str[32];
        sprintf(str, "str%d", str_counter++);
        mips_add_data(output, str, ".asciiz", $3);
        mips_print_str(output, str);
      }
    | KWPRINT '(' ID ')' { 
        sym* entry = symtab_get_sym(&st, $3);
        if (entry == NULL){
          add_not_existing_sym_log($3, &logger, yylineno);
        } else {
          mips_print_var(output, entry);
        }
      }
    ;

E: 
      ID {
        sym* entry = symtab_get_sym(&st, $1);
        if (entry == NULL) {
          add_not_existing_sym_log($1, &logger, yylineno);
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

    output = mips_create_output();
    if (!output) {
        fprintf(stderr, "Failed to create MIPS output.\n");
        return 1;
    }

    error_logger_init(&logger, 100, argv[1]);

    yyparse();

    if (logger.nb_errors != 0) {
        for (int i = 0; i < logger.nb_errors; i++) {
            fprintf(stderr, "Error in file %s at line %d: %s\n",
              logger.filename,
              logger.error_lines[i],
              logger.errors[i]);
            fprintf(stderr, "    > %s\n", logger.error_contexts[i]);
        }
    }
    else {
      mips_write_to_file(output, "output.s");
    }
    
    mips_free(output);
    error_logger_free(&logger);
}

int yyerror(char* s) {
    printf("Error : %s\n", s);
    return 0;
}
