CC = gcc
FLEX = flex
BISON = bison
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Isrc -Ibuild
BISONFLAGS = -Wall -Wcounterexamples -Werror --report=all

.PHONY: all test clean
all: cplus

build:
	mkdir -p build

build/parser.tab.c build/parser.tab.h &: src/parser.y | build
	$(BISON) $(BISONFLAGS) --defines=build/parser.tab.h -o build/parser.tab.c $<

build/lex.yy.c: src/lexer.l build/parser.tab.h | build
	$(FLEX) -o $@ $<

COMPILER_SRC = src/main.c src/tree.c src/compiler.c src/assembly.c

cplus: build/parser.tab.c build/lex.yy.c $(COMPILER_SRC) src/compiler.h src/support.h
	$(CC) $(CPPFLAGS) $(CFLAGS) build/parser.tab.c build/lex.yy.c $(COMPILER_SRC) $(LDFLAGS) -o $@


test: cplus
	python3 -B tests/run.py

clean:
	rm -f cplus cplus.exe build/parser.tab.c build/parser.tab.h build/parser.output build/lex.yy.c
