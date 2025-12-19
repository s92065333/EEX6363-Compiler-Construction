#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "ast.h"
#include <stdio.h>

// Enhanced Symbol Table Entry
typedef struct {
    char *name;                     // Symbol name
    DataType type;                  // Data type
    char *scope;                    // Scope name
    SymbolCategory category;        // Category (var/func/class/attribute)
    int lineNumber;                 // Declaration line number
    int isDeclared;                 // Whether symbol is declared
    int isUsed;                     // Whether symbol is used
    int isPublic;                   // Visibility (for attributes)
    int isPrivate;                  // Visibility (for attributes)
    
    // Function-specific attributes
    DataType returnType;            // Return type for functions
    int parameterCount;             // Number of parameters
    char **parameterTypes;          // Parameter types
    char **parameterNames;          // Parameter names
    
    // Class-specific attributes
    char *className;                // Class name for attributes
    int isConstructor;              // Whether it's a constructor
    
    // Array-specific attributes
    int arraySize;                  // Array size
    DataType elementType;           // Element type for arrays
    
    // Code generation attributes
    int memoryOffset;               // Memory offset for variables
    int isInRegister;              // Whether variable is in a register
    int registerId;                // Register ID if in register
} SymbolEntry;

// Error Entry
typedef struct {
    int lineNumber;
    char *message;
    char *severity;                 // "ERROR" or "WARNING"
} SemanticError;

// Semantic Analyzer Structure
typedef struct {
    SymbolEntry *symbolTable;       // Symbol table
    int symbolCount;                // Number of symbols
    int maxSymbols;                 // Maximum symbols
    
    SemanticError *errors;          // Error list
    int errorCount;                 // Number of errors
    int maxErrors;                  // Maximum errors
    
    char *currentScope;             // Current scope
    char *currentClass;              // Current class
    ASTNode *ast;                   // Abstract Syntax Tree
} SemanticAnalyzer;

// Function prototypes
SemanticAnalyzer* createSemanticAnalyzer(ASTNode *ast);
void freeSemanticAnalyzer(SemanticAnalyzer *analyzer);

// Symbol table operations
SymbolEntry* addSymbol(SemanticAnalyzer *analyzer, char *name, DataType type, 
                      char *scope, SymbolCategory category, int lineNumber);
SymbolEntry* lookupSymbol(SemanticAnalyzer *analyzer, char *name, char *scope);
SymbolEntry* lookupSymbolInScope(SemanticAnalyzer *analyzer, char *name, char *scope);
void enterScope(SemanticAnalyzer *analyzer, char *scopeName);
void exitScope(SemanticAnalyzer *analyzer);

// Error handling
void addError(SemanticAnalyzer *analyzer, int lineNumber, char *message);
void addWarning(SemanticAnalyzer *analyzer, int lineNumber, char *message);
void printErrors(SemanticAnalyzer *analyzer);
void printErrorsToFile(SemanticAnalyzer *analyzer, FILE *file);

// Semantic analysis phases
void performSemanticAnalysis(SemanticAnalyzer *analyzer);
void buildSymbolTable(SemanticAnalyzer *analyzer, ASTNode *node);
void performSemanticChecks(SemanticAnalyzer *analyzer, ASTNode *node);
void checkUnusedVariables(SemanticAnalyzer *analyzer);

// Type checking functions
int isTypeCompatible(DataType type1, DataType type2);
DataType getExpressionType(SemanticAnalyzer *analyzer, ASTNode *expr);
int checkAssignment(SemanticAnalyzer *analyzer, ASTNode *assignment);
int checkFunctionCall(SemanticAnalyzer *analyzer, ASTNode *functionCall);
int checkReturnStatement(SemanticAnalyzer *analyzer, ASTNode *returnStmt);
int checkWriteStatement(SemanticAnalyzer *analyzer, ASTNode *writeStmt);

// Output functions
void generateSymbolTableFile(SemanticAnalyzer *analyzer, char *filename);
void generateErrorFile(SemanticAnalyzer *analyzer, char *filename);
void printSymbolTable(SemanticAnalyzer *analyzer);
void printSymbolTableToFile(SemanticAnalyzer *analyzer, FILE *file);

// Utility functions
char* createScopeName(char *parent, char *child);
int isNumericType(DataType type);
int isAssignmentOperator(char *op);
char* getOperatorString(char *op);

#endif // SEMANTIC_ANALYZER_H