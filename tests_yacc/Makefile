lex=minimal.l
yacc=minimal.y
output=compiler

all: y.tab.o lex.yy.o
	gcc y.tab.o lex.yy.o -lfl -ly -o $(output)

y.tab.o: $(yacc)
	yacc -d $(yacc)
	gcc -c y.tab.c

lex.yy.o: $(lex)
	lex $(lex)
	gcc -c lex.yy.c

clean: 
	rm -f *.o y.tab.c lex.yy.c y.tab.h $(output)
