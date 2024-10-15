lex_path=../../lex_analyzer.l

all: lex.yy.c
	gcc lex.yy.c ../../symbtab.c main.c -DTEST -lfl -o lex.exe

lex.yy.c: $(lex_path)
	lex $(lex_path)

clean:
	rm -f lex.yy.c lex.exe