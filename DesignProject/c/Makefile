# Makefile for Compiler Design Project
# Compiler Construction - EEX6363

CC = gcc
FLEX = flex
BISON = bison
CFLAGS = -Wall -g
LDFLAGS = -lfl

# Source files
LEXER = lexer.l
PARSER = parser.y
SOURCES = main.c ast.c semantic_analyzer.c codegen.c symtab.c
GENERATED = lex.yy.c parser.tab.c parser.tab.h

# Object files
OBJECTS = $(SOURCES:.c=.o) lex.yy.o parser.tab.o

# Executable
TARGET = compiler

# Default target
all: $(TARGET)

# Build the compiler
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "Build successful! Executable: ./$(TARGET)"

# Generate lexer
lex.yy.c: $(LEXER)
	$(FLEX) $(LEXER)

# Generate parser
parser.tab.c parser.tab.h: $(PARSER)
	$(BISON) -d $(PARSER)

# Compile object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean generated files
clean:
	rm -f $(TARGET) $(OBJECTS) $(GENERATED) *.output
	rm -f symbol_table.txt semantic_errors.txt output.s output_errors.txt
	@echo "Clean completed."

# Test target
test: $(TARGET)
	@echo "Running test suite..."
	@for test in ../source-files/*.src; do \
		echo "Testing: $$test"; \
		./$(TARGET) $$test output.s || true; \
	done

# Rebuild everything
rebuild: clean all

.PHONY: all clean test rebuild

# Dependencies
main.o: main.c ast.h semantic_analyzer.h codegen.h parser.tab.h
ast.o: ast.c ast.h
semantic_analyzer.o: semantic_analyzer.c semantic_analyzer.h ast.h
codegen.o: codegen.c codegen.h ast.h semantic_analyzer.h
symtab.o: symtab.c symtab.h common.h
lex.yy.o: lex.yy.c parser.tab.h common.h
parser.tab.o: parser.tab.c parser.tab.h ast.h semantic_analyzer.h codegen.h

