SHELL := /bin/bash
CC   := cc
LEX  := flex
YACC := bison
TARGET := scanner_demo

all: $(TARGET)

$(TARGET): parser.tab.c lex.yy.c
	$(CC) parser.tab.c lex.yy.c -o $(TARGET) -lfl

parser.tab.c parser.tab.h: parser.y
	$(YACC) -d -o parser.tab.c parser.y

lex.yy.c: scanner.l parser.tab.h
	$(LEX) -o $@ $<

clean:
	rm -f $(TARGET) parser.tab.c parser.tab.h y.tab.c y.tab.h lex.yy.c