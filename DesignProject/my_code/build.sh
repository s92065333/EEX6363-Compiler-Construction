
flex lexer.l 

bison -d parser.y

gcc lex.yy.c parser.tab.c symtab.c ast.c semantic_analyzer.c codegen.c main.c -o compiler.exe


