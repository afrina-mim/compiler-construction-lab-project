.RECIPEPREFIX = >

CC      := gcc
CFLAGS  := -Wall -Wextra -g -Isrc/ast -Isrc/symbol_table -Isrc/semantic -Isrc/codegen -Isrc/optimizer -Ibuild
BUILD   := build
TARGET  := mcc

C_SRCS  := src/main.c src/ast/ast.c src/symbol_table/symtab.c \
           src/semantic/semantic.c src/codegen/codegen.c src/optimizer/fold.c
C_OBJS  := $(patsubst %.c,$(BUILD)/%.o,$(C_SRCS))
OBJS    := $(C_OBJS) $(BUILD)/parser.tab.o $(BUILD)/lex.yy.o
HEADERS := $(wildcard src/*/*.h)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS)
> $(CC) $(CFLAGS) -o $@ $(OBJS)

$(BUILD)/%.o: %.c $(HEADERS)
> @mkdir -p $(dir $@)
> $(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/parser.tab.c: src/parser/parser.y src/ast/ast.h
> @mkdir -p $(BUILD)
> bison -d -o $@ $<

$(BUILD)/parser.tab.h: $(BUILD)/parser.tab.c

$(BUILD)/lex.yy.c: src/lexer/lexer.l $(BUILD)/parser.tab.h
> flex -o $@ $<

$(BUILD)/parser.tab.o: $(BUILD)/parser.tab.c $(HEADERS)
> $(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/lex.yy.o: $(BUILD)/lex.yy.c $(BUILD)/parser.tab.h $(HEADERS)
> $(CC) $(CFLAGS) -Wno-unused-function -c $< -o $@

test: $(TARGET)
> @bash tests/run_tests.sh

clean:
> rm -rf $(BUILD) $(TARGET)
