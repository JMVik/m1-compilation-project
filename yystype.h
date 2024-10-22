#ifndef YYSTYPE_H
#define YYSTYPE_H

#define IDENTIFIER 100
#define KEYWORD 101
#define SYMBOL 102
#define ENTIER 200
#define FLOAT 201
#define STRING 300

typedef union YYSTYPE {
    int ival;
    float fval;
    char* sval;
} YYSTYPE;

extern YYSTYPE yylval;

#define YYSTYPE YYSTYPE

#endif