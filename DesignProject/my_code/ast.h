#ifndef AST_H
#define AST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// AST Node Types
typedef enum {
    AST_PROGRAM,
    AST_CLASS_DECL,
    AST_FUNCTION_DECL,
    AST_ATTRIBUTE_DECL,
    AST_VAR_DECL,
    AST_PARAM_DECL,
    AST_IMPLEMENTATION,
    AST_STATEMENT_LIST,
    AST_ASSIGNMENT,
    AST_FUNCTION_CALL,
    AST_IF_STATEMENT,
    AST_WHILE_STATEMENT,
    AST_RETURN_STATEMENT,
    AST_READ_STATEMENT,
    AST_WRITE_STATEMENT,
    AST_EXPRESSION,
    AST_BINARY_OP,
    AST_UNARY_OP,
    AST_IDENTIFIER,
    AST_INTEGER_LITERAL,
    AST_FLOAT_LITERAL,
    AST_ARRAY_ACCESS,
    AST_MEMBER_ACCESS,
    AST_TYPE_SPECIFIER
} ASTNodeType;

// Data Types
typedef enum {
    TYPE_INTEGER,
    TYPE_FLOAT,
    TYPE_VOID,
    TYPE_CLASS,
    TYPE_ARRAY,
    TYPE_UNKNOWN
} DataType;

// Symbol Categories
typedef enum {
    CATEGORY_VARIABLE,
    CATEGORY_FUNCTION,
    CATEGORY_CLASS,
    CATEGORY_ATTRIBUTE,
    CATEGORY_PARAMETER,
    CATEGORY_LOCAL
} SymbolCategory;

// AST Node Structure
typedef struct ASTNode {
    ASTNodeType nodeType;
    char *value;                    // String value (for identifiers, literals)
    DataType dataType;             // Data type of the node
    int lineNumber;                // Line number in source
    int columnNumber;              // Column number in source
    
    // Tree structure
    struct ASTNode *left;          // Left child
    struct ASTNode *right;         // Right child
    struct ASTNode *next;          // Next sibling (for lists)
    struct ASTNode *children;      // First child (for complex nodes)
    
    // Semantic attributes
    char *scope;                   // Scope name
    SymbolCategory category;       // Symbol category
    int isDeclared;               // Whether symbol is declared
    int isUsed;                   // Whether symbol is used
} ASTNode;

// Function prototypes
ASTNode* createASTNode(ASTNodeType type, char *value, int line, int col);
ASTNode* createASTNodeWithType(ASTNodeType type, char *value, DataType dataType, int line, int col);
void addChild(ASTNode *parent, ASTNode *child);
void addSibling(ASTNode *node, ASTNode *sibling);
void printAST(ASTNode *root, int level);
void printASTToFile(ASTNode *root, int level, FILE *file);
void freeAST(ASTNode *root);
DataType getDataTypeFromString(char *typeStr);
char* getStringFromDataType(DataType type);
char* getStringFromNodeType(ASTNodeType type);
char* getStringFromCategory(SymbolCategory category);

#endif // AST_H
