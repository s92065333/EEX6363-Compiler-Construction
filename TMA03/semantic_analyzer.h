#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "ast.h"
#include <stdio.h>

/* Semantic analyzer types and prototypes */
typedef struct {
    char *name;
    DataType type;
    char *scope;
    SymbolCategory category;
    int lineNumber;
    int isDeclared;
    int isUsed;
    int isPublic;
    int isPrivate;

    DataType returnType;
    int parameterCount;
    char **parameterTypes;
    char **parameterNames;

    char *className;
    int isConstructor;

    int arraySize;
    DataType elementType;
} SymbolEntry;

typedef struct {
    int lineNumber;
    char *message;
    char *severity;
} SemanticError;

typedef struct {
    SymbolEntry *symbolTable;
    int symbolCount;
    int maxSymbols;

    SemanticError *errors;
    int errorCount;
    int maxErrors;

    char *currentScope;
    char *currentClass;
    ASTNode *ast;
} SemanticAnalyzer;

/* Creation / destruction */
SemanticAnalyzer* createSemanticAnalyzer(ASTNode *ast);
void freeSemanticAnalyzer(SemanticAnalyzer *analyzer);

/* Symbol table operations */
SymbolEntry* addSymbol(SemanticAnalyzer *analyzer, char *name, DataType type,
                      char *scope, SymbolCategory category, int lineNumber);
SymbolEntry* lookupSymbol(SemanticAnalyzer *analyzer, char *name, char *scope);
SymbolEntry* lookupSymbolInScope(SemanticAnalyzer *analyzer, char *name, char *scope);
void enterScope(SemanticAnalyzer *analyzer, char *scopeName);
void exitScope(SemanticAnalyzer *analyzer);

/* Error handling */
void addError(SemanticAnalyzer *analyzer, int lineNumber, char *message);
void addWarning(SemanticAnalyzer *analyzer, int lineNumber, char *message);
void printErrors(SemanticAnalyzer *analyzer);
void printErrorsToFile(SemanticAnalyzer *analyzer, FILE *file);

/* Analysis phases */
void performSemanticAnalysis(SemanticAnalyzer *analyzer);
void buildSymbolTable(SemanticAnalyzer *analyzer, ASTNode *node);
void performSemanticChecks(SemanticAnalyzer *analyzer, ASTNode *node);

/* Type checking */
int isTypeCompatible(DataType type1, DataType type2);
DataType getExpressionType(SemanticAnalyzer *analyzer, ASTNode *expr);
int checkAssignment(SemanticAnalyzer *analyzer, ASTNode *assignment);
int checkFunctionCall(SemanticAnalyzer *analyzer, ASTNode *functionCall);
int checkReturnStatement(SemanticAnalyzer *analyzer, ASTNode *returnStmt);

/* Output */
void generateSymbolTableFile(SemanticAnalyzer *analyzer, char *filename);
void generateErrorFile(SemanticAnalyzer *analyzer, char *filename);
void printSymbolTable(SemanticAnalyzer *analyzer);
void printSymbolTableToFile(SemanticAnalyzer *analyzer, FILE *file);

/* Utilities */
char* createScopeName(char *parent, char *child);
int isNumericType(DataType type);
int isAssignmentOperator(char *op);
char* getOperatorString(char *op);

#endif // SEMANTIC_ANALYZER_H
