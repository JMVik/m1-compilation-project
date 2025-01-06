lex=analyser_lex.l
yacc=analyser_syn.y
output=corec
src_dir=src
bin_dir=bin

DEBUG=1

CFLAGS=$(if $(filter 1,$(DEBUG)),-DDEBUG=1,)

deps=$(shell find $(src_dir) -name '*.c')
deps_o=$(patsubst $(src_dir)/%.c,$(bin_dir)/%.o,$(deps))

all: $(bin_dir) $(bin_dir)/y.tab.o $(bin_dir)/lex.yy.o $(deps_o)
	gcc $(bin_dir)/*.o -lfl -ly -o $(output)

$(bin_dir):
	mkdir -p $(bin_dir)

$(bin_dir)/y.tab.o: $(yacc) $(bin_dir)
	yacc -d $(yacc)
	gcc $(CFLAGS) -c y.tab.c -o $(bin_dir)/y.tab.o

$(bin_dir)/lex.yy.o: $(lex) $(bin_dir)
	lex $(lex)
	gcc $(CFLAGS) -c lex.yy.c -o $(bin_dir)/lex.yy.o

$(bin_dir)/%.o: $(src_dir)/%.c $(bin_dir)
	gcc $(CFLAGS) -c $< -o $(bin_dir)/$(notdir $@)

test:
	bash -c "\
		cd tests && ./test.sh\
	"\

clean: 
	rm -rf $(bin_dir) *.o y.tab.c lex.yy.c y.tab.h $(output)
