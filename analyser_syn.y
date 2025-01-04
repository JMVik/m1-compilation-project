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
    iterlist tmp_iterlist = {0};
    dimlist tmp_dimlist = {0};
    exprlist tmp_exprlist = {0};
%}

%union {
    char* sval;
    int ival;
    float fval;
    op_type op;
    cmp_type cmp;
    expr* expr;
    iter* iter;
}

%token KWPROG KWDEF KWLOC KWREC KWDOM KWPRINTSTR KWPRINT KWREAD KWPIN KWPOUT KWPINOUT KWIN KWRANGE
%token Main 
%token <sval> ID STRING
%token <ival> TINT
%token <fval> TFLOAT
%token <op> TOP_ASSIGN
%token <cmp> TCMP
%type <expr> E T F ELTARG
%type <op> OP_ASSIGN
%type <sval> CALL ARRAY ARRAYREF
%type <iter> D

%right '='
%left '+' '-'
%left '*' '/' '%'
%right UMINUS

%%
PROG:
    KWPROG ID '{' LFONC KWDEF Main { begin_function_declaration("Main"); } 
    '{' LOC DOM                    { declare_function_iterations();      } 
    REC '}'                        { end_function_declaration();         } 
    '}'                            { end_program_declaration();          }
    ;

LFONC:
      LFONC FONC 
    | /* ε */
    ;

FONC:
    KWDEF ID { begin_function_declaration($2); } 
    '{' ARGS { declare_function_arguments();   }
    LOC DOM  { declare_function_iterations();  } 
    REC '}'  { end_function_declaration();     }
    ;

ARGS:
      '[' SECTIONARGS LARGS ']' 
    | '[' ']'
    ;

SECTIONARGS:
      KWPIN ARGLIST    { function_define_arguments(&tmp_arglist, ARGS_IN);    }
    | KWPOUT ARGLIST   { function_define_arguments(&tmp_arglist, ARGS_OUT);   }
    | KWPINOUT ARGLIST { function_define_arguments(&tmp_arglist, ARGS_INOUT); }
    ;

LARGS:
      LARGS ';' SECTIONARGS 
    | /* ε */
    ;

ARGLIST:
      ARGLIST ',' ELTARG { add_to_arglist(&tmp_arglist, $3); }
    | ELTARG             { add_to_arglist(&tmp_arglist, $1); }
    ;

ELTARG:
      ID { $$ = get_new_string_expr($1); }
    | ARRAY { $$ = get_new_string_expr($1); tmp_arglist.dims[tmp_arglist.nb] = tmp_dimlist; }
    ;

DOM:
      KWDOM DOMLIST { function_define_iterlist(&tmp_iterlist); }
    | KWDOM 
    | /* ε */
    ;

DOMLIST:
      DOMLIST ',' D { add_to_iterlist(&tmp_iterlist, $3); }
    | D             { add_to_iterlist(&tmp_iterlist, $1); }
    ;

D:
    ID KWIN '[' E KWRANGE E ']' { $$ = get_new_iter($1, $4, $6); }
    ;

LOC:
      KWLOC LDECL 
    | KWLOC 
    | /* ε */
    ;

LDECL:
      LDECL ',' DECL 
    | DECL
    ;

DECL:
      ID       { declare_symbol($1, VT_INT, true);      }
    | ID '=' E { declare_symbol_with_value($1, $3);     }
    | ARRAY    { declare_array($1, &tmp_dimlist, true); }
    ;

ARRAY:
    '(' ID ',' DLIST ')' { $$ = $2; }
    ;

DLIST:
      DLIST ',' E { add_to_dimlist(&tmp_dimlist, $3); }
    | E           { add_to_dimlist(&tmp_dimlist, $1); }
    ;

REC:
    KWREC BLOCKINST
    ;

BLOCKINST:
      '{' LISTEI '}' 
    | I
    ;

LISTEI:
      LISTEI ';' I | I
    ;

I:
      COND
    | ID OP_ASSIGN E            { handle_operation($1, $2, $3);                      }
    | ARRAYREF OP_ASSIGN E      { handle_array_operation($1, $2, &tmp_exprlist, $3); }
    | KWPRINTSTR '(' STRING ')' { printstr($3);                                      }
    | KWPRINT '(' ID ')'        { printid($3);                                       }
    | KWPRINT '(' CALL ')'      { print_res_func($3);                                }
    | KWPRINT '(' ARRAYREF ')'  { print_array_value($3, &tmp_exprlist);              }
    | KWREAD '(' ID ')'         { handle_read($3);                                   } 
    | CALL
    ;

CALL:
      ID '(' LCALL ')'
    | ID '(' ')' { $$ = $1; handle_func_call($1); }
    ;

LCALL:
      LCALL ',' CALL 
    | LCALL ',' PRECINST 
    | CALL 
    | PRECINST 
    ;

PRECINST:
    '%' TINT
    ;

ARRAYREF:
    ID '[' ELIST ']' { $$ = $1; }
    ;

ELIST:
      ELIST ',' E { add_to_exprlist(&tmp_exprlist, $3); }
    | E           { add_to_exprlist(&tmp_exprlist, $1); }
    ;

OP_ASSIGN:
      '='        { $$ = OP_EQUAL;  }
    | TOP_ASSIGN { $$ = $1;        }
    ;

E:
      E '+' T            { $$ = compute_operation($1, OP_PLUS, $3);  }
    | E '-' T            { $$ = compute_operation($1, OP_MINUS, $3); }
    | '-' E %prec UMINUS { $$ = compute_unary_minus($2);             }
    | T                  { $$ = $1;                                  }
    ;

T:
      T '*' F { $$ = compute_operation($1, OP_MULT, $3); }
    | T '/' F { $$ = compute_operation($1, OP_DIV, $3);  }
    | T '%' F { $$ = compute_operation($1, OP_MOD, $3);  }
    | F       { $$ = $1;                                 }
    ;

F:
      '(' E ')' { $$ = $2;                     }
    |  ID       { $$ = get_symbol_expr($1);    }
    | TINT      { $$ = get_new_int_expr($1);   }
    | TFLOAT    { $$ = get_new_float_expr($1); }
    ;

COND:
    E TCMP E { handle_start_condition($1, $2, $3); } 
    '?' B    { handle_finish_condition_true();     }
    ':' B    { handle_finish_condition_false();    }
    ;

B: 
      BLOCKINST 
    | /* ε */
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
    pending_calls_init();

    yyparse();
    
    check_pending_calls();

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
    pending_calls_free();
}

int yyerror(char* s) {
    extern char* yytext;
    char buffer[256];
    
    if (strcmp(s, "syntax error") == 0) {
        if (yytext[0] == '\0') {
            snprintf(buffer, sizeof(buffer), 
                "Erreur de syntaxe : fin de fichier inattendue");
        } else if (yytext[0] == '"') {
            snprintf(buffer, sizeof(buffer), 
                "Erreur de syntaxe : chaîne de caractères non terminée");
        } else if (strchr("{}[](),;=+-*/%", yytext[0])) {
            snprintf(buffer, sizeof(buffer), 
                "Erreur de syntaxe : symbole inattendu '%s'", yytext);
        } else {
            snprintf(buffer, sizeof(buffer), 
                "Erreur de syntaxe près de '%s'", yytext);
        }
    } else if (strstr(s, "syntax error, expecting") == s) {
        snprintf(buffer, sizeof(buffer),
            "Erreur de syntaxe : '%s' attendu mais trouvé '%s'", s + 23, yytext);
    } else {
        snprintf(buffer, sizeof(buffer), "Erreur de syntaxe : %s", s);
    }
    
    error_logger_add("%s", buffer);
    return 0;
}
