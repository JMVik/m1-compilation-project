%{
    //#define YY_NO_UNISTD_H 1
    #include "src/types.h"
    #include "y.tab.h"
    #include "src/lexer.h"
%}

%option yylineno
%option noyywrap

STRING  \"[^"]*\"
COMMENT "/*"([^*]|\*+[^/])*"*/"
ID      [a-zA-Z0-9_]*[a-zA-Z_][a-zA-Z0-9_]*
INT     [0-9]+
FLOAT   [0-9]+(\.[0-9]+)?

%%
{STRING} { yylval.sval = strdup(yytext); return STRING; }
"==" { yylval.cmp = CMP_EQUAL; return TCMP; }
"!=" { yylval.cmp = CMP_NOT_EQUAL; return TCMP; }
"<"  { yylval.cmp = CMP_LESS; return TCMP; }
"<=" { yylval.cmp = CMP_LESS_EQUAL; return TCMP; }
">"  { yylval.cmp = CMP_GREATER; return TCMP; }
">=" { yylval.cmp = CMP_GREATER_EQUAL; return TCMP; }
"+=" { yylval.op = OP_PLUS; return TOP_ASSIGN; }
"-=" { yylval.op = OP_MINUS; return TOP_ASSIGN; }
"*=" { yylval.op = OP_MULT; return TOP_ASSIGN; }
"/=" { yylval.op = OP_DIV; return TOP_ASSIGN; }
"%=" { yylval.op = OP_MOD; return TOP_ASSIGN; }
"def" { return KWDEF; }
"prog" { return KWPROG; }
"Loc:" { return KWLOC; }
"Rec:" { return KWREC; }
"Dom:" { return KWDOM; }
"Main" { return Main; }
"printstr" { return KWPRINTSTR; }
"print" { return KWPRINT; }
"read" { return KWREAD; }
"in:" { return KWPIN; }
"out:" { return KWPOUT; }
"inout:" { return KWPINOUT; }
"in" { return KWIN; }
".." { return KWRANGE; }
"{"|"}"|"("|")"|";"|"="|","|"+"|"-"|"*"|"/"|"%"|"["|"]"|"?"|":" { return yytext[0]; }
{ID} { yylval.sval = strdup(yytext); return ID; }
{INT} { yylval.ival = atoi(yytext); return TINT; }
{FLOAT} { yylval.fval = atof(yytext); return TFLOAT; }
{COMMENT} ;
[ \t\n\r]+ ;
. ;
%%
