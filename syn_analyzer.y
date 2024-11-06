%{
    #include <stdio.h>
    #include "symbtab.h"
    #include "yystype.h"

    extern int yylex();
    extern int yyerror();
%}

/*
1) Le problème est que la définition des token de deux lignes en dessous ne va pas matcher la définition de l'enum KEYWORD et SYMBOL 
du fichier wordtoken.h, actuellement je ne sais pas comment faire pour dire à yacc qu'il y a une définition de token dans un autre
fichier donc pour le moment on déclare les tokens ici.
On aurait pas ce problème si on ne déclarait pas de tokens (enum KEYWORD et SYMBOL) dans wordtoken.h et que dans le lex on utilisait juste y.tab.h
mais comme un veut avoir un executable avec juste le lex on pourrait potentiellement se servir de la compilation conditionnelle pour n'avoir 
dans wordtoken.h que la def des enums ssi il y a #ifdef TEST et dans le cas contraire on devrait se servir de y.tab.h.

2) Autre problème on a des règles de conflits shift/reduce pour plusieurs règles de la grammaire, je sais pas comment faire pour régler ces 
trucs donc bonne chance à celui qui prendra la suite. On peut le voir quand on fait make il nous met des warning, on peut compiler avec 
yacc -d --Wcounterexamples syn_analyser.y pour voir un peu mais j'y capte rien. J'ai un peu la flemme actuellement. Bisous
*/
%token KWPROG ID KWDEF KWLOC KWINARGS KWOUTARGS KWINOUTARGS KWDOM KWIN KWREC KWREAD KWPRINT KWPRINTSTR
%token SDOUBLE_POINT SLOET SGOET SEQUAL
%token Main CHAINE TENTIER TFLOTTANT
%token PLUSEQUAL MINUSEQUAL MULTEQUAL DIVEQUAL

%start PROG
%right '='
%right PLUSEQUAL MINUSEQUAL MULTEQUAL DIVEQUAL
%left '+' '-'
%left '*' '/' '%'
%right UMINUS

%%
PROG : 
    KWPROG ID '{' LFONC KWDEF Main '{' LOC DOM REC '}' '}'
    ;

LFONC : 
      LFONC FONC 
    | /* epsilon */ {  }
    ;

FONC : 
    KWDEF ID '{' ARGS LOC DOM REC '}'
    ;
    
LOC : 
      KWLOC LDECL 
    | KWLOC 
    | /* epsilon */ {  }
    ;

LDECL : 
      LDECL ',' DECL 
    | DECL
    ;

DECL : 
      ID
    | ID '=' E
    | ARRAY
    ;

ARRAY : 
    '(' ID ',' DLIST ')'
    ;

DLIST : 
      DLIST ',' E 
    | E
    ;

ARGS : 
      '[' SECTIONARGS LARGS ']' 
    | '[' ']'
    ;

LARGS : 
      LARGS ';' SECTIONARGS 
    | /* epsilon */ {  }
    ;

SECTIONARGS : 
      KWINARGS ARGLIST 
    | KWOUTARGS ARGLIST 
    | KWINOUTARGS ARGLIST
    ;

ARGLIST : 
      ARGLIST ',' ELTARG
    | ELTARG
    ;

ELTARG : 
      ARRAY 
    | ID
    ;

DOM : 
      KWDOM DOMLIST 
    | KWDOM 
    | /* epsilon */
    ;

DOMLIST : 
      DOMLIST ',' D
    | D
    ;

D : 
    ID KWIN '[' E SDOUBLE_POINT E ']'
    ;

REC : 
    KWREC BLOCKINST
    ;

BLOCKINST : 
      '{' LISTEI '}' 
    | IA
    ;

LISTEI : 
      LISTEI ';' I 
    | I
    ;

IA:
      COND
    | ARRAYREF OP E
    | ID OP E
    | CALL // appel de fonction
    | KWREAD '(' ID ')'
    | KWPRINT '(' CALL ')'
    | KWPRINT '(' ARRAY ')'
    | KWPRINT '(' PRECINST ')'
    | KWPRINTSTR '(' CHAINE ')'

I : 
      IA
    | /* epsilon */ {  }
    ;

OP :  
      '+' 
    | '-' 
    | '*' 
    | '/'
    | '='
    | PLUSEQUAL
    | MINUSEQUAL
    | MULTEQUAL
    | DIVEQUAL
    ;

CALL : 
      FUNC_CALL 
    | ID
    ;

FUNC_CALL :
    ID '(' LCALL ')'
    ;

LCALL : 
      LCALL ',' CALL 
    | LCALL ',' PRECINST 
    | CALL 
    | PRECINST
    ;

PRECINST : 
    '%' TENTIER
    ;

ARRAYREF : 
    ID '[' ELIST ']'
    ;

ELIST : 
      ELIST ',' E 
    | E
    ;

E : 
      E '+' T
    | E '-' T 
    | '-' E %prec UMINUS
    | T
    ;

T : 
      T '*' F 
    | T '/' F 
    | T '%' F 
    | F
    ;

F : 
      '(' E ')' 
    | ID 
    | FUNC_CALL 
    | ARRAYREF 
    | TENTIER 
    | TFLOTTANT
    ;

COND : 
    E OPREL E '?' B ':' B
    ;

B : 
      BLOCKINST 
    | /* epsilon */ {  }
    ;

OPREL : 
      '<' 
    | '>' 
    | SLOET 
    | SGOET 
    | SEQUAL
    ;
%%

int main(int argc, char** argv) {
    yyparse();
}

int yyerror(char* s) {
    printf("Error : %s\n", s);
    return 0;
}
