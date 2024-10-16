lex_path=lex_analyzer.l
symbtab_path=symbtab.c
wordtoken_path=wordtoken.c

lex_main_test_path=tests/lex/main.c

lex_c=lex.yy.c
lex_test_c=lex_test.c
lex_exec=lex.exe

all: $(lex_c)
	gcc $(lex_c) $(symbtab_path) -lfl -o $(lex_exec)

$(lex_c): $(lex_path)
	lex $(lex_path)

test: lex_test.c
	gcc $(lex_test_c) $(symbtab_path) $(wordtoken_path) $(lex_main_test_path) -DTEST -lfl -o $(lex_exec)

$(lex_test_c): $(lex_path)
	lex -o $(lex_test_c) $(lex_path)

clean:
	rm -f $(lex_c) $(lex_test_c) $(lex_exec)