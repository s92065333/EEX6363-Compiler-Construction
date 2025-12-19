/*
 * main.c - Main Compiler Driver
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "semantic_analyzer.h"
#include "codegen.h"
#include "parser.tab.h"

// External declarations
extern ASTNode *astRoot;
extern FILE *yyin;
extern int yyparse(void);
void yyerror(const char *s);

// Function prototypes
void printUsage(const char *progName);
int compileFile(const char *inputFile, const char *outputFile);

int main(int argc, char *argv[]) {

    printf("\n============================================================\n");
    printf("                     MINI COMPILER                          \n");
    printf("               Compiler Construction - EEX6363              \n");
    printf("            The Open University of Sri Lanka                \n");
    printf("============================================================\n\n");

    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    char *outputFilename = (argc >= 3) ? argv[2] : "output.s";
    char *inputFilename = argv[1];

    printf("Input File :  %s\n", inputFilename);
    printf("Output File:  %s\n\n", outputFilename);

    int result = compileFile(inputFilename, outputFilename);

    if (result == 0) {
        printf("\n============================================================\n");
        printf("               Compilation Completed Successfully            \n");
        printf("============================================================\n\n");

        printf("Generated Files:\n");
        printf("  - %s                (assembly output)\n", outputFilename);
        printf("  - symbol_table.txt         (symbol table)\n");
        printf("  - semantic_errors.txt      (semantic errors)\n");

        char errorFilename[256];
        strncpy(errorFilename, outputFilename, 250);
        char *ext = strrchr(errorFilename, '.');

        if (ext) strcpy(ext, "_errors.txt");
        else strcat(errorFilename, "_errors.txt");

        printf("  - %s   (codegen errors)\n", errorFilename);

    } else {
        printf("\n============================================================\n");
        printf("                    Compilation Failed                       \n");
        printf("============================================================\n");
    }

    return result;
}

void printUsage(const char *progName) {
    printf("Usage:\n");
    printf("  %s <input_file> [output_asm_file]\n\n", progName);

    printf("Arguments:\n");
    printf("  input_file        Source program (.src or .txt)\n");
    printf("  output_asm_file   Optional output assembly file\n\n");

    printf("Examples:\n");
    printf("  %s test.src output.s\n", progName);
    printf("  %s test.src\n", progName);
}

int compileFile(const char *inputFile, const char *outputFile) {

    printf("------------------------------------------------------------\n");
    printf("         Phase 1 and 2: Lexical + Syntax Analysis           \n");
    printf("------------------------------------------------------------\n");

    FILE *input = fopen(inputFile, "r");
    if (!input) {
        printf("Error: Cannot open input file '%s'\n", inputFile);
        return 1;
    }

    yyin = input;
    printf("Parsing source file...\n");

    int parseResult = yyparse();

    if (parseResult != 0) {
        printf("Syntax analysis failed.\n");
        fclose(input);
        return 1;
    }

    printf("Syntax analysis completed successfully.\n");
    fclose(input);

    if (!astRoot) {
        printf("Error: No AST generated.\n");
        return 1;
    }

    printf("\n====================== ABSTRACT SYNTAX TREE ======================\n");
    printAST(astRoot, 0);
    printf("===================================================================\n\n");

    printf("------------------------------------------------------------\n");
    printf("                  Phase 3: Semantic Analysis                \n");
    printf("------------------------------------------------------------\n");

    SemanticAnalyzer *analyzer = createSemanticAnalyzer(astRoot);
    if (!analyzer) {
        printf("Error: Failed to initialize semantic analyzer.\n");
        freeAST(astRoot);
        return 1;
    }

    printf("Building symbol table...\n");
    performSemanticAnalysis(analyzer);

    generateSymbolTableFile(analyzer, "symbol_table.txt");
    printf("Symbol table saved to: symbol_table.txt\n");

    generateErrorFile(analyzer, "semantic_errors.txt");
    printf("Semantic errors saved to: semantic_errors.txt\n");

    printf("\nSymbol Table Summary:\n");
    printSymbolTable(analyzer);

    printf("\nSemantic Errors / Warnings:\n");
    printErrors(analyzer);

    int hasErrors = 0;
    for (int i = 0; i < analyzer->errorCount; i++) {
        if (strcmp(analyzer->errors[i].severity, "ERROR") == 0) {
            hasErrors = 1;
            break;
        }
    }

    if (hasErrors) {
        printf("\nWarning: Semantic errors detected. Code generation may be incomplete.\n");
    }

    printf("\n------------------------------------------------------------\n");
    printf("                    Phase 4: Code Generation                \n");
    printf("------------------------------------------------------------\n");

    CodeGenerator *codegen = createCodeGenerator(analyzer, astRoot, outputFile);
    if (!codegen) {
        printf("Error: Failed to initialize code generator.\n");
        freeSemanticAnalyzer(analyzer);
        freeAST(astRoot);
        return 1;
    }

    generateCode(codegen);

    freeCodeGenerator(codegen);
    freeSemanticAnalyzer(analyzer);
    freeAST(astRoot);

    return 0;
}

void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
}
