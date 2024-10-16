#include <stdio.h>
#include <string.h>
#include "symbtab.h"

#ifdef TEST
    #include "tests/lex/yystype.h"
#endif

// Fonctions sur la recherche/sauvegarde des identifiants
int add_identifier(char *text){
    st.ind++;
    st.tab[st.ind] = strdup(text);
    yylval.ival = st.ind;
    return IDENTIFIER;
}

int find_index_for_identifier(char *text){
    for(int i=0; i < st.ind + 1; i++){
        if (strcmp(st.tab[i], text) == 0){
            yylval.ival = i;
            return IDENTIFIER;
        }
    }
    return add_identifier(text);
}

char* find_identifier(int index){
    return st.tab[index];
}

void initiate_symbtab(){
    add_identifier("Main");
}

void print_symbtab(){
    printf("\n");
    printf("\t\t SYMBOL TABLE (%d symbol(s))\t\n", st.ind + 1);
    printf("\t-------------------------------------------------\n");
    printf("\t|     index\t|\tsymbol\t\t\t|\n");
    printf("\t-------------------------------------------------\n");
    for(int i = 0; i < st.ind + 1; i++){
        printf("\t|\t%d\t|\t%s\t\t", i, st.tab[i]);
        if (strlen(st.tab[i]) < 8){
            printf("\t");
        }
        printf("|\n");
    }
    printf("\t-------------------------------------------------\n");
}