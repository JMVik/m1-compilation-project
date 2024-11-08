%{
    #include "y.tab.h"
%}

STRING \"[^"]*\"
COMMENT "/*"([^*]|\*+[^/])*"*/"
ID      [a-zA-Z0-9_]*[a-zA-Z_][a-zA-Z0-9_]*
ENTIER  [0-9]+

%%
{STRING} { yylval.sval = strdup(yytext); return CHAINE; }
"{"|"}"|"("|")"|";"|"=" { return yytext[0]; }
"def" { return KWDEF; }
"prog" { return KWPROG; }
"Loc:" { return KWLOC; }
"Rec:" { return KWREC; }
"Main" { return Main; }
"printstr" { return KWPRINTSTR; }
"print" { return KWPRINT; }
{ID} { yylval.sval = strdup(yytext); return ID; }
{ENTIER} { yylval.ival = atoi(yytext); return TENTIER; }
{COMMENT} ;
[ \t\n\r]+ ;
. ;
%%
