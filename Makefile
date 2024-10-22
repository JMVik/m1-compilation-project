lex=lex_analyzer.l
yacc=syn_analyzer.y
deps=symbtab.c wordtoken.c
output=compiler

lex_test_c=lex_test.c
lex_main_test_path=tests/lex/main.c
lex_test_exe=lex.exe

deps_o=$(patsubst %.c,%.o,$(deps))

all: y.tab.o lex.yy.o $(deps_o)
	gcc y.tab.o lex.yy.o $(deps_o) -lfl -ly -o $(output)

y.tab.o: $(yacc)
	yacc -d $(yacc)
	gcc -c y.tab.c

lex.yy.o: $(lex)
	lex $(lex)
	gcc -c lex.yy.c

test: $(deps_o) $(lex)
	lex -o $(lex_test_c) $(lex)
	gcc $(lex_test_c) $(deps_o) $(lex_main_test_path) -DTEST -lfl -o $(lex_test_exe)

$(deps_o): $(deps)
	gcc -c $(deps)

clean: 
	rm -f *.o y.tab.c lex.yy.c y.tab.h $(output) $(lex_test_exe) $(lex_test_c)
