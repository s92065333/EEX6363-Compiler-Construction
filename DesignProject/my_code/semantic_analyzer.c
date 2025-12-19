#include "semantic_analyzer.h"
#include <string.h>
#include <stdlib.h>

// Create semantic analyzer
SemanticAnalyzer* createSemanticAnalyzer(ASTNode *ast) {
    SemanticAnalyzer *analyzer = (SemanticAnalyzer*)malloc(sizeof(SemanticAnalyzer));
    if (!analyzer) {
        fprintf(stderr, "Memory allocation error for semantic analyzer\n");
        exit(1);
    }
    
    analyzer->maxSymbols = 1000;
    analyzer->symbolTable = (SymbolEntry*)calloc(analyzer->maxSymbols, sizeof(SymbolEntry));
    analyzer->symbolCount = 0;
    
    analyzer->maxErrors = 500;
    analyzer->errors = (SemanticError*)calloc(analyzer->maxErrors, sizeof(SemanticError));
    analyzer->errorCount = 0;
    
    analyzer->currentScope = strdup("global");
    analyzer->currentClass = NULL;
    analyzer->ast = ast;
    
    return analyzer;
}

// Free semantic analyzer
void freeSemanticAnalyzer(SemanticAnalyzer *analyzer) {
    if (!analyzer) return;
    
    // Free symbol table
    for (int i = 0; i < analyzer->symbolCount; i++) {
        if (analyzer->symbolTable[i].name) free(analyzer->symbolTable[i].name);
        if (analyzer->symbolTable[i].scope) free(analyzer->symbolTable[i].scope);
        if (analyzer->symbolTable[i].className) free(analyzer->symbolTable[i].className);
        if (analyzer->symbolTable[i].parameterTypes) {
            for (int j = 0; j < analyzer->symbolTable[i].parameterCount; j++) {
                if (analyzer->symbolTable[i].parameterTypes[j]) 
                    free(analyzer->symbolTable[i].parameterTypes[j]);
                if (analyzer->symbolTable[i].parameterNames[j]) 
                    free(analyzer->symbolTable[i].parameterNames[j]);
            }
            free(analyzer->symbolTable[i].parameterTypes);
            free(analyzer->symbolTable[i].parameterNames);
        }
    }
    free(analyzer->symbolTable);
    
    // Free errors
    for (int i = 0; i < analyzer->errorCount; i++) {
        if (analyzer->errors[i].message) free(analyzer->errors[i].message);
        if (analyzer->errors[i].severity) free(analyzer->errors[i].severity);
    }
    free(analyzer->errors);
    
    if (analyzer->currentScope) free(analyzer->currentScope);
    if (analyzer->currentClass) free(analyzer->currentClass);
    
    free(analyzer);
}

// Add symbol to symbol table
SymbolEntry* addSymbol(SemanticAnalyzer *analyzer, char *name, DataType type, 
                      char *scope, SymbolCategory category, int lineNumber) {
    if (analyzer->symbolCount >= analyzer->maxSymbols) {
        fprintf(stderr, "Symbol table overflow!\n");
        return NULL;
    }
    
    // Check for duplicate declaration in same scope
    SymbolEntry *existing = lookupSymbolInScope(analyzer, name, scope);
    if (existing) {
        char errorMsg[200];
        sprintf(errorMsg, "Duplicate declaration of symbol '%s' in scope '%s'", name, scope);
        addError(analyzer, lineNumber, errorMsg);
        return existing;
    }
    
    SymbolEntry *entry = &analyzer->symbolTable[analyzer->symbolCount];
    entry->name = strdup(name);
    entry->type = type;
    entry->scope = strdup(scope);
    entry->category = category;
    entry->lineNumber = lineNumber;
    entry->isDeclared = 1;
    entry->isUsed = 0;
    entry->isPublic = 0;
    entry->isPrivate = 0;
    entry->returnType = TYPE_VOID;
    entry->parameterCount = 0;
    entry->parameterTypes = NULL;
    entry->parameterNames = NULL;
    entry->className = NULL;
    entry->isConstructor = 0;
    entry->arraySize = 0;
    entry->elementType = TYPE_UNKNOWN;
    entry->memoryOffset = 0;
    entry->isInRegister = 0;
    entry->registerId = -1;
    
    analyzer->symbolCount++;
    return entry;
}

// Lookup symbol in current scope and parent scopes
SymbolEntry* lookupSymbol(SemanticAnalyzer *analyzer, char *name, char *scope) {
    // First try current scope
    SymbolEntry *entry = lookupSymbolInScope(analyzer, name, scope);
    if (entry) return entry;
    
    // Try parent scopes (simplified - just try global scope)
    if (strcmp(scope, "global") != 0) {
        entry = lookupSymbolInScope(analyzer, name, "global");
        if (entry) return entry;
    }
    
    return NULL;
}

// Lookup symbol in specific scope
SymbolEntry* lookupSymbolInScope(SemanticAnalyzer *analyzer, char *name, char *scope) {
    for (int i = 0; i < analyzer->symbolCount; i++) {
        if (strcmp(analyzer->symbolTable[i].name, name) == 0 && 
            strcmp(analyzer->symbolTable[i].scope, scope) == 0) {
            return &analyzer->symbolTable[i];
        }
    }
    return NULL;
}

// Enter new scope
void enterScope(SemanticAnalyzer *analyzer, char *scopeName) {
    if (analyzer->currentScope) {
        free(analyzer->currentScope);
    }
    analyzer->currentScope = strdup(scopeName);
}

// Exit current scope
void exitScope(SemanticAnalyzer *analyzer) {
    // Simplified - just go back to global
    if (analyzer->currentScope) {
        free(analyzer->currentScope);
    }
    analyzer->currentScope = strdup("global");
}

// Add error
void addError(SemanticAnalyzer *analyzer, int lineNumber, char *message) {
    if (analyzer->errorCount >= analyzer->maxErrors) {
        fprintf(stderr, "Error list overflow!\n");
        return;
    }
    
    SemanticError *error = &analyzer->errors[analyzer->errorCount];
    error->lineNumber = lineNumber;
    error->message = strdup(message);
    error->severity = strdup("ERROR");
    analyzer->errorCount++;
}

// Add warning
void addWarning(SemanticAnalyzer *analyzer, int lineNumber, char *message) {
    if (analyzer->errorCount >= analyzer->maxErrors) {
        fprintf(stderr, "Error list overflow!\n");
        return;
    }
    
    SemanticError *error = &analyzer->errors[analyzer->errorCount];
    error->lineNumber = lineNumber;
    error->message = strdup(message);
    error->severity = strdup("WARNING");
    analyzer->errorCount++;
}

// Print errors
void printErrors(SemanticAnalyzer *analyzer) {
    printf("\n=== SEMANTIC ERRORS ===\n");
    if (analyzer->errorCount == 0) {
        printf("No semantic errors found.\n");
        return;
    }
    
    for (int i = 0; i < analyzer->errorCount; i++) {
        printf("Line %d: %s - %s\n", 
               analyzer->errors[i].lineNumber,
               analyzer->errors[i].severity,
               analyzer->errors[i].message);
    }
}

// Print errors to file
void printErrorsToFile(SemanticAnalyzer *analyzer, FILE *file) {
    if (!file) return;
    
    fprintf(file, "=== SEMANTIC ERRORS ===\n");
    if (analyzer->errorCount == 0) {
        fprintf(file, "No semantic errors found.\n");
        return;
    }
    
    for (int i = 0; i < analyzer->errorCount; i++) {
        fprintf(file, "Line %d: %s - %s\n", 
                analyzer->errors[i].lineNumber,
                analyzer->errors[i].severity,
                analyzer->errors[i].message);
    }
}

// Check type compatibility
int isTypeCompatible(DataType type1, DataType type2) {
    if (type1 == type2) return 1;
    
    // Allow integer to float conversion
    if (type1 == TYPE_INTEGER && type2 == TYPE_FLOAT) return 1;
    if (type1 == TYPE_FLOAT && type2 == TYPE_INTEGER) return 1;
    
    return 0;
}

// Get expression type
DataType getExpressionType(SemanticAnalyzer *analyzer, ASTNode *expr) {
    if (!expr) return TYPE_UNKNOWN;
    
    switch (expr->nodeType) {
        case AST_INTEGER_LITERAL:
            return TYPE_INTEGER;
        case AST_FLOAT_LITERAL:
            return TYPE_FLOAT;
        case AST_IDENTIFIER: {
            SymbolEntry *entry = lookupSymbol(analyzer, expr->value, analyzer->currentScope);
            if (entry) {
                entry->isUsed = 1;
                return entry->type;
            }
            char errorMsg[200];
            sprintf(errorMsg, "Undeclared variable '%s'", expr->value);
            addError(analyzer, expr->lineNumber, errorMsg);
            return TYPE_UNKNOWN;
        }
        case AST_BINARY_OP: {
            DataType leftType = getExpressionType(analyzer, expr->left);
            DataType rightType = getExpressionType(analyzer, expr->right);
            
            // For arithmetic operations, return the "higher" type
            if (leftType == TYPE_FLOAT || rightType == TYPE_FLOAT) {
                return TYPE_FLOAT;
            }
            return TYPE_INTEGER;
        }
        default:
            return TYPE_UNKNOWN;
    }
}

// Check assignment
int checkAssignment(SemanticAnalyzer *analyzer, ASTNode *assignment) {
    if (!assignment || assignment->nodeType != AST_ASSIGNMENT) return 0;
    
    ASTNode *left = assignment->left;
    ASTNode *right = assignment->right;
    
    if (left->nodeType == AST_IDENTIFIER) {
        SymbolEntry *entry = lookupSymbol(analyzer, left->value, analyzer->currentScope);
        if (!entry) {
            char errorMsg[200];
            sprintf(errorMsg, "Undeclared variable '%s'", left->value);
            addError(analyzer, left->lineNumber, errorMsg);
            return 0;
        }
        
        DataType leftType = entry->type;
        DataType rightType = getExpressionType(analyzer, right);
        
        if (!isTypeCompatible(leftType, rightType)) {
            char errorMsg[200];
            sprintf(errorMsg, "Type mismatch: cannot assign %s to %s", 
                    getStringFromDataType(rightType),
                    getStringFromDataType(leftType));
            addError(analyzer, assignment->lineNumber, errorMsg);
            return 0;
        }
        
        entry->isUsed = 1;
        return 1;
    }
    
    return 0;
}

// Check function call
int checkFunctionCall(SemanticAnalyzer *analyzer, ASTNode *functionCall) {
    if (!functionCall || functionCall->nodeType != AST_FUNCTION_CALL) return 0;
    
    // Simplified function call checking
    return 1;
}

// Check return statement
int checkReturnStatement(SemanticAnalyzer *analyzer, ASTNode *returnStmt) {
    if (!returnStmt || returnStmt->nodeType != AST_RETURN_STATEMENT) return 0;
    
    // Simplified return checking
    return 1;
}

// Check write statement
int checkWriteStatement(SemanticAnalyzer *analyzer, ASTNode *writeStmt) {
    if (!writeStmt || writeStmt->nodeType != AST_WRITE_STATEMENT) return 0;
    
    // The expression inside write statement will be processed recursively
    // which will mark identifiers as used via getExpressionType
    // We can optionally check the expression type here if needed
    if (writeStmt->left) {
        getExpressionType(analyzer, writeStmt->left);
    }
    
    return 1;
}

// Check for unused variables and generate warnings
void checkUnusedVariables(SemanticAnalyzer *analyzer) {
    for (int i = 0; i < analyzer->symbolCount; i++) {
        SymbolEntry *entry = &analyzer->symbolTable[i];
        
        // Check if variable is declared but never used
        if (entry->category == CATEGORY_VARIABLE && 
            entry->isDeclared == 1 && 
            entry->isUsed == 0) {
            
            char warningMsg[200];
            sprintf(warningMsg, "Variable '%s' is declared but never used", entry->name);
            addWarning(analyzer, entry->lineNumber, warningMsg);
        }
    }
}

// Build symbol table from AST
void buildSymbolTable(SemanticAnalyzer *analyzer, ASTNode *node) {
    if (!node) return;
    
    switch (node->nodeType) {
        case AST_VAR_DECL: {
            if (node->left && node->left->nodeType == AST_IDENTIFIER) {
                addSymbol(analyzer, node->left->value, node->dataType, 
                         analyzer->currentScope, CATEGORY_VARIABLE, node->lineNumber);
            }
            break;
        }
        case AST_FUNCTION_DECL: {
            if (node->left && node->left->nodeType == AST_IDENTIFIER) {
                addSymbol(analyzer, node->left->value, node->dataType, 
                         analyzer->currentScope, CATEGORY_FUNCTION, node->lineNumber);
            }
            break;
        }
        case AST_CLASS_DECL: {
            if (node->left && node->left->nodeType == AST_IDENTIFIER) {
                addSymbol(analyzer, node->left->value, TYPE_CLASS, 
                         analyzer->currentScope, CATEGORY_CLASS, node->lineNumber);
            }
            break;
        }
    }
    
    // Recursively process children
    if (node->children) {
        buildSymbolTable(analyzer, node->children);
    }
    if (node->next) {
        buildSymbolTable(analyzer, node->next);
    }
}

// Perform semantic checks
void performSemanticChecks(SemanticAnalyzer *analyzer, ASTNode *node) {
    if (!node) return;
    
    switch (node->nodeType) {
        case AST_ASSIGNMENT:
            checkAssignment(analyzer, node);
            break;
        case AST_FUNCTION_CALL:
            checkFunctionCall(analyzer, node);
            break;
        case AST_RETURN_STATEMENT:
            checkReturnStatement(analyzer, node);
            break;
        case AST_WRITE_STATEMENT:
            checkWriteStatement(analyzer, node);
            break;
    }
    
    // Recursively process children (left, right, children, next)
    if (node->left) {
        performSemanticChecks(analyzer, node->left);
    }
    if (node->right) {
        performSemanticChecks(analyzer, node->right);
    }
    if (node->children) {
        performSemanticChecks(analyzer, node->children);
    }
    if (node->next) {
        performSemanticChecks(analyzer, node->next);
    }
}

// Main semantic analysis
void performSemanticAnalysis(SemanticAnalyzer *analyzer) {
    printf("Starting semantic analysis...\n");
    
    // Phase 1: Build symbol table
    printf("Phase 1: Building symbol table...\n");
    buildSymbolTable(analyzer, analyzer->ast);
    
    // Phase 2: Perform semantic checks
    printf("Phase 2: Performing semantic checks...\n");
    performSemanticChecks(analyzer, analyzer->ast);
    
    // Phase 3: Check for unused variables (warnings)
    printf("Phase 3: Checking for unused variables...\n");
    checkUnusedVariables(analyzer);
    
    printf("Semantic analysis completed.\n");
}

// Generate symbol table file
void generateSymbolTableFile(SemanticAnalyzer *analyzer, char *filename) {
    FILE *file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "Cannot open file %s for writing\n", filename);
        return;
    }
    
    printSymbolTableToFile(analyzer, file);
    fclose(file);
    printf("Symbol table written to %s\n", filename);
}

// Generate error file
void generateErrorFile(SemanticAnalyzer *analyzer, char *filename) {
    FILE *file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "Cannot open file %s for writing\n", filename);
        return;
    }
    
    printErrorsToFile(analyzer, file);
    fclose(file);
    printf("Semantic errors written to %s\n", filename);
}

// Print symbol table
void printSymbolTable(SemanticAnalyzer *analyzer) {
    printf("\n=== SYMBOL TABLE ===\n");
    printf("%-15s %-10s %-15s %-10s %-5s\n", "Name", "Type", "Scope", "Category", "Line");
    printf("--------------------------------------------------------\n");
    
    for (int i = 0; i < analyzer->symbolCount; i++) {
        SymbolEntry *entry = &analyzer->symbolTable[i];
        printf("%-15s %-10s %-15s %-10s %-5d\n", 
               entry->name,
               getStringFromDataType(entry->type),
               entry->scope,
               getStringFromCategory(entry->category),
               entry->lineNumber);
    }
    printf("--------------------------------------------------------\n");
}

// Print symbol table to file
void printSymbolTableToFile(SemanticAnalyzer *analyzer, FILE *file) {
    if (!file) return;
    
    fprintf(file, "=== SYMBOL TABLE ===\n");
    fprintf(file, "%-15s %-10s %-15s %-10s %-5s\n", "Name", "Type", "Scope", "Category", "Line");
    fprintf(file, "--------------------------------------------------------\n");
    
    for (int i = 0; i < analyzer->symbolCount; i++) {
        SymbolEntry *entry = &analyzer->symbolTable[i];
        fprintf(file, "%-15s %-10s %-15s %-10s %-5d\n", 
                entry->name,
                getStringFromDataType(entry->type),
                entry->scope,
                getStringFromCategory(entry->category),
                entry->lineNumber);
    }
    fprintf(file, "--------------------------------------------------------\n");
}