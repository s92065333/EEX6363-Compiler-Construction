#!/bin/bash

# Strict mode: stop on first error
set -e  

echo "Running Flex..."
flex lexer.l && echo "Flex done."

echo "Running Bison..."
bison -d parser.y && echo "Bison done."

echo "Compiling with GCC..."
gcc lex.yy.c parser.tab.c symtab.c ast.c semantic_analyzer.c codegen.c main.c -o compiler -lfl && echo "GCC compile done."

echo "Build successful! Executable: ./compiler"
echo "Usage: ./compiler <input_file> [output_asm_file]"
