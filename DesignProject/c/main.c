/*
 * main.c - Main Compiler Driver
 * 
 * This file integrates all phases of the compiler:
 * 1. Lexical Analysis (scanner.l)
 * 2. Syntax Analysis (parser.y)
 * 3. Semantic Analysis (semantic_analyzer.c)
 * 4. Code Generation (codegen.c)
 * 
 * Compiler Construction - EEX6363
 * The Open University of Sri Lanka
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "semantic_analyzer.h"
#include "codegen.h"
#include "parser.tab.h"

// External declarations from parser
extern ASTNode *astRoot;
extern FILE *yyin;
extern int yyparse(void);
void yyerror(const char *s);

// Function prototypes
void printUsage(const char *progName);
int compileFile(const char *inputFile, const char *outputFile);

int main(int argc, char *argv[]) {
    printf("========================================\n");
    printf("  COMPILER - Design Project\n");
    printf("  Compiler Construction - EEX6363\n");
    printf("  The Open University of Sri Lanka\n");
    printf("========================================\n\n");
    
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    // Determine output filename
    char *outputFilename = (argc >= 3) ? argv[2] : "output.s";
    char *inputFilename = argv[1];
    
    printf("Input file:  %s\n", inputFilename);
    printf("Output file: %s\n\n", outputFilename);
    
    // Compile the file
    int result = compileFile(inputFilename, outputFilename);
    
    if (result == 0) {
        printf("\n========================================\n");
        printf("Compilation completed successfully!\n");
        printf("========================================\n");
        printf("\nGenerated files:\n");
        printf("  - %s (assembly code)\n", outputFilename);
        printf("  - symbol_table.txt (symbol table)\n");
        printf("  - semantic_errors.txt (semantic errors)\n");
        
        // Check for error file
        char errorFilename[256];
        strncpy(errorFilename, outputFilename, 250);
        char *ext = strrchr(errorFilename, '.');
        if (ext) {
            strcpy(ext, "_errors.txt");
        } else {
            strcat(errorFilename, "_errors.txt");
        }
        printf("  - %s (code generation errors)\n", errorFilename);
    } else {
        printf("\n========================================\n");
        printf("Compilation failed with errors.\n");
        printf("========================================\n");
    }
    
    return result;
}

void printUsage(const char *progName) {
    printf("Usage: %s <input_file> [output_asm_file]\n", progName);
    printf("\n");
    printf("Arguments:\n");
    printf("  input_file      Source file to compile (.src or .txt)\n");
    printf("  output_asm_file Optional: Output assembly file (default: output.s)\n");
    printf("\n");
    printf("Example:\n");
    printf("  %s test.src output.s\n", progName);
    printf("  %s test.src\n", progName);
}

int compileFile(const char *inputFile, const char *outputFile) {
    // Phase 1: Lexical Analysis + Phase 2: Syntax Analysis
    printf("Phase 1: Lexical Analysis\n");
    printf("Phase 2: Syntax Analysis\n");
    printf("-------------------------\n");
    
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
        printf("Error: No Abstract Syntax Tree generated.\n");
        return 1;
    }
    
    // Print AST (optional, for debugging)
    printf("\n=== Abstract Syntax Tree ===\n");
    printAST(astRoot, 0);
    printf("\n");
    
    // Phase 3: Semantic Analysis
    printf("\nPhase 3: Semantic Analysis\n");
    printf("-------------------------\n");
    
    SemanticAnalyzer *analyzer = createSemanticAnalyzer(astRoot);
    if (!analyzer) {
        printf("Error: Failed to create semantic analyzer.\n");
        freeAST(astRoot);
        return 1;
    }
    
    printf("Building symbol table...\n");
    performSemanticAnalysis(analyzer);
    
    // Generate symbol table file
    generateSymbolTableFile(analyzer, "symbol_table.txt");
    printf("Symbol table written to symbol_table.txt\n");
    
    // Generate error file
    generateErrorFile(analyzer, "semantic_errors.txt");
    printf("Semantic errors written to semantic_errors.txt\n");
    
    // Print results
    printf("\nSymbol Table Summary:\n");
    printSymbolTable(analyzer);
    
    printf("\nSemantic Errors/Warnings:\n");
    printErrors(analyzer);
    
    // Check for critical errors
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
    
    // Phase 4: Code Generation
    printf("\nPhase 4: Code Generation\n");
    printf("-----------------------\n");
    
    CodeGenerator *codegen = createCodeGenerator(analyzer, astRoot, outputFile);
    if (!codegen) {
        printf("Error: Failed to create code generator.\n");
        freeSemanticAnalyzer(analyzer);
        freeAST(astRoot);
        return 1;
    }
    
    // Generate code
    generateCode(codegen);
    
    // Cleanup
    freeCodeGenerator(codegen);
    freeSemanticAnalyzer(analyzer);
    freeAST(astRoot);
    
    return 0;
}

void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
}

