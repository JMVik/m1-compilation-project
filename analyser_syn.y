%{
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdbool.h>
    #include "src/symtab.h"
    #include "src/actions.h"
    #include "src/intermediate.h"
    #include "src/lexer.h"
    #include "src/error_logger.h"

    #define VERSION "1.0"
    #define AUTHORS "Créateurs : Jean-Matthieu Toussaint, Guillaume Schoefolt, Hugo Horlacher, Ethan Usselmann"
    
    #define YYDEBUG 1
    extern FILE* yyin;
    extern int yylex();
    extern int yyerror();
%}

%union 
{
    char* sval;
    int ival;
    float fval;
    cmp_type cmp;
    op_type op;
    struct symbol* sym_ptr;
    int is_empty;
}

%token KWPROG KWDEF KWLOC KWREC KWDOM KWPRINTSTR KWPRINT KWREAD KWPIN KWPOUT KWPINOUT KWIN KWRANGE
%token Main 
%token <cmp> TCMP
%token <sval> ID STRING
%token <ival> TINT
%token <fval> TFLOAT
%token <op> TOP_ASSIGN
%type <op> OP_ASSIGN
%type <sval> CALL ARRAY
%type <sym_ptr> E F T ARRAYREF
%type <is_empty> B

%right '='
%left '+' '-'
%left '*' '/' '%'
%right UMINUS

%%
PROG:
    KWPROG ID '{' LFONC KWDEF Main { declare_function("Main");  }
    '{' LOCDOMREC '}' '}'          { end_program_declaration(); }
    ;

LFONC:
      LFONC FONC 
    | /* ε */
    ;

FONC:
    KWDEF ID { declare_function($2); }
    '{' ARGS LOCDOMREC '}'
    ;

LOCDOMREC:
    LOC { end_declare_locales();  }
    DOM
    REC { end_declare_function(); }
    ;

ARGS:
      '[' SECTIONARGS LARGS ']' 
    | '[' ']'
    ;

SECTIONARGS:
      KWPIN    { select_arglist_type(ARGS_IN);    } ARGLIST
    | KWPOUT   { select_arglist_type(ARGS_OUT);   } ARGLIST
    | KWPINOUT { select_arglist_type(ARGS_INOUT); } ARGLIST
    ;

LARGS:
      LARGS ';' SECTIONARGS 
    | /* ε */
    ;

ARGLIST:
      ARGLIST ',' ELTARG
    | ELTARG
    ;

ELTARG:
      ID    { declare_argument($1); }
    | ARRAY { declare_argument($1); }
    ;

DOM:
      KWDOM DOMLIST
    | KWDOM 
    | /* ε */
    ;

DOMLIST:
      DOMLIST ',' D
    | D
    ;

D:
    ID KWIN '[' E { declare_expr_start_iteration(); }
    KWRANGE E ']' { declare_iteration($1, $4, $7);  }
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
      ID        { declare_variable($1, true);            }
    | ID '=' E  { declare_variable_assign($1, $3, true); }
    | ARRAY     { declare_array(true);                   }
    ;

ARRAY:
    '(' ID        { start_array_declaration($2); }
    ',' DLIST ')' { $$ = $2;                     }
    ;

DLIST:
      DLIST ',' { start_dimension(); } E { add_dimension_to_array($4); }
    | { start_dimension(); } E           { add_dimension_to_array($2); }
    ;

REC:
    KWREC BLOCKINST
    ;

BLOCKINST:
      '{' LISTEI '}' 
    | I 
    ;

LISTEI:
      LISTEI ';' { start_instruction(); } I { end_instruction(); }
    | { start_instruction(); } I { end_instruction(); }
    ;

I:
      COND
    | ID OP_ASSIGN E            { handle_assign($1, $2, $3);           }
    | ARRAYREF OP_ASSIGN E      { handle_assign_array($1, $2, $3);     }
    | KWPRINTSTR '(' STRING ')' { printstr($3);                        }
    | KWPRINT '(' ID ')'        { printid($3);                         }
    | KWPRINT '(' CALL ')'      { call_function($3); printrescall($3); }
    | KWPRINT '(' ARRAYREF ')'  { print_array_value($3);               }
    | KWREAD '(' ID ')'         { readid($3);                          }
    | CALL                      { call_function($1);                   }
    ;

CALL:
      ID '(' LCALL ')' { $$ = $1; }
    | ID '(' ')'       { $$ = $1; }
    ;

LCALL:
      LCALL ',' CALL      { call_function($3); }
    | LCALL ',' PRECINST 
    | CALL                { call_function($1); }
    | PRECINST 
    ;

PRECINST:
    '%' TINT
    ;

ARRAYREF:
      ID '['    { start_array_ref($1); }
      ELIST ']' { $$ = finish_array_ref();  }
    ;

ELIST:
      ELIST ',' E { compute_array_dim($3); }
    | E           { compute_array_dim($1); }
    ;

OP_ASSIGN:
      '='        { $$ = OP_EQUAL; }
    | TOP_ASSIGN
    ;

E:
      E '+' T             { $$ = expr_op_new($1, OP_PLUS, $3);     }
    | E '-' T             { $$ = expr_op_new($1, OP_MINUS, $3);    }
    | '-' E %prec UMINUS  { $$ = expr_op_new($2, OP_UMINUS, NULL); }
    | T                   { $$ = $1;                               }
    ;

T:
      T '*' F { $$ = expr_op_new($1, OP_MULT, $3); }
    | T '/' F { $$ = expr_op_new($1, OP_DIV, $3);  }
    | T '%' F { $$ = expr_op_new($1, OP_MOD, $3);  }
    | F       { $$ = $1;                           }
    ;

F:
      { start_expr_par(); } '(' E ')' { $$ = end_expr_par($3); }
    |  ID       { $$ = expr_var_new($1);                       }
    | TINT      { $$ = expr_int_new($1);                       }
    | TFLOAT    { $$ = expr_float_new($1);                     }
    | CALL      { $$ = expr_var_new($1);                       }
    | ARRAYREF  { $$ = $1;                                     }  
    ;

COND:
    E TCMP E { declare_condition($1, $2, $3); }
    '?' { start_cond_true();  } B { finish_cond_true($7);   }
    ':' { start_cond_false(); } B { finish_cond_false($11); }
    ;

B: 
      BLOCKINST { $$ = false; }
    | /* ε */   { $$ = true;  }
    ;
%%

int main(int argc, char **argv) 
{
#if YYDEBUG
    yydebug = 0;
#endif

    if (argc > 6) 
    {
        fprintf(stderr, "Usage: %s [-version] [-tos] [-o <name>] [<file_in>]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    char *output_file = "output.s";
    bool show_version = false;
    bool show_tos = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-version") == 0) {
            show_version = true;
        } else if (strcmp(argv[i], "-tos") == 0) {
            show_tos = true;
        } else if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 < argc) {
                output_file = argv[++i];
            } else {
                fprintf(stderr, "Erreur : Option -o requiert un nom de fichier.\n");
                exit(EXIT_FAILURE);
            }
        } else {
            yyin = fopen(argv[i], "r");
            if (!yyin) {
                perror("Erreur d'ouverture du fichier");
                exit(EXIT_FAILURE);
            }
        }
    }

    if (show_version) {
        printf("Version : %s\n", VERSION);
        printf("%s\n", AUTHORS);
        printf("Retirer l'option -version pour compiler le programme.\n");
        return 0;
    }

    symtab_init();
    error_logger_init(argv[1]);

    yyparse();

    if (show_tos) {
        symtab_print();
    }

    if (logger->nb_errors != 0)
        print_logged_errors();
    else
        generate_mips(output_file);

    symtab_free();
    error_logger_free();
    
    if (yyin) fclose(yyin);
    return 0;
}

int yyerror(char* s) 
{
    extern char* yytext;
    char buffer[256];
    
    if (strcmp(s, "syntax error") == 0) 
    {
        if (yytext[0] == '\0') 
            snprintf(buffer, sizeof(buffer), "Erreur de syntaxe : fin de fichier inattendue");
        else if (yytext[0] == '"') 
            snprintf(buffer, sizeof(buffer), "Erreur de syntaxe : chaîne de caractères non terminée");
        else if (strchr("{}[](),;=+-*/%", yytext[0]))
            snprintf(buffer, sizeof(buffer), "Erreur de syntaxe : symbole inattendu '%s'", yytext);
        else 
            snprintf(buffer, sizeof(buffer), "Erreur de syntaxe près de '%s'", yytext);
    } 
    else if (strstr(s, "syntax error, expecting") == s) 
        snprintf(buffer, sizeof(buffer), "Erreur de syntaxe : '%s' attendu mais trouvé '%s'", s + 23, yytext);
    else
        snprintf(buffer, sizeof(buffer), "Erreur de syntaxe : %s", s);
    
    error_logger_add("%s", buffer);
    return 0;
}
