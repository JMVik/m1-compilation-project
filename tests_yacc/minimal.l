%{
    #include "y.tab.h"
%}

STRING \"[^"]*\"
COMMENT "/*"([^*]|\*+[^/])*"*/"
ID      [a-zA-Z0-9_]*[a-zA-Z_][a-zA-Z0-9_]*

%%
{STRING} { yylval.sval = strdup(yytext); return CHAINE; }
"{"|"}"|"("|")"|";" { return yytext[0]; }
"printstr" { return KWPRINTSTR; }
"def" { return KWDEF; }
"prog" { return KWPROG; }
"Rec:" { return KWREC; }
"Main" { return Main; }
{ID} { yylval.sval = strdup(yytext); return ID; }
{COMMENT} ;
[ \t\n\r]+ ;
. ;
%%
