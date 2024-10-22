lex=lex_analyzer.l
yacc=syn_analyzer.y
deps=symbtab.c wordtoken.c
output=compiler

deps_o=$(patsubst %.c,%.o,$(deps))

all: y.tab.o lex.yy.o $(deps_o)
	gcc y.tab.o lex.yy.o $(deps_o) -lfl -ly -o $(output)

y.tab.o: $(yacc)
	yacc -d $(yacc)
	gcc -c y.tab.c

lex.yy.o: $(lex)
	lex $(lex)
	gcc -c lex.yy.c

$(deps_o): $(deps)
	gcc -c $(deps)

clean: 
	rm -f *.o y.tab.c lex.yy.c y.tab.h $(output)
