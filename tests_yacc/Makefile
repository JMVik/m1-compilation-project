lex=minimal.l
yacc=minimal.y
output=cmat
deps=mips.c actions.c symtab.c error_logger.c actions/declarations.c actions/functions.c actions/io.c actions/operations.c

deps_o=$(notdir $(patsubst %.c,%.o,$(deps)))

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
