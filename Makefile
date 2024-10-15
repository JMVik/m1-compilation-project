lex_path=lex_analyzer.l

test: lex_test.c
	gcc lex_test.c symbtab.c tests/lex/main.c -DTEST -lfl -o lex.exe

lex_test.c: $(lex_path)
	lex -o lex_test.c $(lex_path)

clean:
	rm -f lex_test.c lex.exe