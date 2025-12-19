#include "ast.h"

// Create a new AST node
ASTNode* createASTNode(ASTNodeType type, char *value, int line, int col) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Memory allocation error for AST node\n");
        exit(1);
    }
    
    node->nodeType = type;
    node->value = value ? strdup(value) : NULL;
    node->dataType = TYPE_UNKNOWN;
    node->lineNumber = line;
    node->columnNumber = col;
    node->left = NULL;
    node->right = NULL;
    node->next = NULL;
    node->children = NULL;
    node->scope = NULL;
    node->category = CATEGORY_VARIABLE;
    node->isDeclared = 0;
    node->isUsed = 0;
    
    return node;
}

// Create a new AST node with data type
ASTNode* createASTNodeWithType(ASTNodeType type, char *value, DataType dataType, int line, int col) {
    ASTNode *node = createASTNode(type, value, line, col);
    node->dataType = dataType;
    return node;
}

// Add a child to a parent node
void addChild(ASTNode *parent, ASTNode *child) {
    if (!parent || !child) return;
    
    if (parent->children == NULL) {
        parent->children = child;
    } else {
        ASTNode *current = parent->children;
        while (current->next) {
            current = current->next;
        }
        current->next = child;
    }
}

// Add a sibling to a node
void addSibling(ASTNode *node, ASTNode *sibling) {
    if (!node || !sibling) return;
    
    ASTNode *current = node;
    while (current->next) {
        current = current->next;
    }
    current->next = sibling;
}

// Helper function to count children
static int countChildren(ASTNode *node) {
    int count = 0;
    if (node->left) count++;
    if (node->right) count++;
    if (node->children) {
        ASTNode *child = node->children;
        while (child) {
            count++;
            child = child->next;
        }
    }
    return count;
}

// Helper function to print tree prefix
static void printTreePrefix(int level, int *prefixStack, int isLast) {
    for (int i = 0; i < level; i++) {
        if (i == level - 1) {
            // Last level - print connector
            if (isLast) {
                printf("└── ");
            } else {
                printf("├── ");
            }
        } else {
            // Previous levels - print vertical line or space
            if (prefixStack[i]) {
                printf("│   ");
            } else {
                printf("    ");
            }
        }
    }
}

// Print AST with tree structure
static void printASTRecursive(ASTNode *root, int level, int *prefixStack, int isLast, int isSibling, int isProgramDirectChild) {
    if (!root) return;
    
    // Print tree prefix (only if not a sibling at same level)
    if (level > 0 && !isSibling) {
        printTreePrefix(level, prefixStack, isLast);
    } else if (isSibling && level > 0) {
        // For siblings, show them as children of parent
        printTreePrefix(level, prefixStack, isLast);
    }
    
    // Print node information
    printf("%s", getStringFromNodeType(root->nodeType));
    if (root->value) {
        printf(" (%s)", root->value);
    }
    if (root->dataType != TYPE_UNKNOWN) {
        printf(" [%s]", getStringFromDataType(root->dataType));
    }
    printf(" [Line %d]", root->lineNumber);
    printf("\n");
    
    // Update prefix stack for children
    if (level > 0 && !isSibling) {
        prefixStack[level - 1] = !isLast;
    }
    
    // Collect all children (left, right, children list, and siblings if at root level)
    int childCount = 0;
    ASTNode *children[20]; // Increased for more children
    if (root->left) children[childCount++] = root->left;
    if (root->right) children[childCount++] = root->right;
    if (root->children) {
        ASTNode *child = root->children;
        while (child && childCount < 20) {
            children[childCount++] = child;
            child = child->next;
        }
    }
    
    // For root PROGRAM node, also include direct siblings as children
    if (level == 0 && root->nodeType == AST_PROGRAM && root->next) {
        ASTNode *sibling = root->next;
        while (sibling && childCount < 20) {
            children[childCount++] = sibling;
            sibling = sibling->next;
        }
    }
    
    // Print all children
    for (int i = 0; i < childCount; i++) {
        int childIsLast = (i == childCount - 1);
        // Mark if this is a direct child of PROGRAM (level 1 from root)
        int childIsProgramDirectChild = (level == 0 && root->nodeType == AST_PROGRAM);
        printASTRecursive(children[i], level + 1, prefixStack, childIsLast, 0, childIsProgramDirectChild);
    }
    
    // Print siblings only if:
    // 1. Not a direct child of PROGRAM (to avoid duplicates - siblings are already collected as PROGRAM children)
    // 2. Not at root level for PROGRAM node
    if (root->next && !isProgramDirectChild && (level > 0 || root->nodeType != AST_PROGRAM)) {
        printASTRecursive(root->next, level, prefixStack, isLast, 1, isProgramDirectChild);
    }
}

// Print AST with indentation
void printAST(ASTNode *root, int level) {
    if (!root) return;
    
    int prefixStack[100] = {0}; // Stack to track prefix lines
    printASTRecursive(root, 0, prefixStack, 1, 0, 0);
}

// Helper function to print tree prefix to file
static void printTreePrefixToFile(int level, int *prefixStack, int isLast, FILE *file) {
    for (int i = 0; i < level; i++) {
        if (i == level - 1) {
            // Last level - print connector
            if (isLast) {
                fprintf(file, "└── ");
            } else {
                fprintf(file, "├── ");
            }
        } else {
            // Previous levels - print vertical line or space
            if (prefixStack[i]) {
                fprintf(file, "│   ");
            } else {
                fprintf(file, "    ");
            }
        }
    }
}

// Print AST to file with tree structure
static void printASTToFileRecursive(ASTNode *root, int level, int *prefixStack, int isLast, int isSibling, int isProgramDirectChild, FILE *file) {
    if (!root || !file) return;
    
    // Print tree prefix (only if not a sibling at same level)
    if (level > 0 && !isSibling) {
        printTreePrefixToFile(level, prefixStack, isLast, file);
    } else if (isSibling && level > 0) {
        // For siblings, show them as children of parent
        printTreePrefixToFile(level, prefixStack, isLast, file);
    }
    
    // Print node information
    fprintf(file, "%s", getStringFromNodeType(root->nodeType));
    if (root->value) {
        fprintf(file, " (%s)", root->value);
    }
    if (root->dataType != TYPE_UNKNOWN) {
        fprintf(file, " [%s]", getStringFromDataType(root->dataType));
    }
    fprintf(file, " [Line %d]", root->lineNumber);
    fprintf(file, "\n");
    
    // Update prefix stack for children
    if (level > 0 && !isSibling) {
        prefixStack[level - 1] = !isLast;
    }
    
    // Collect all children (left, right, children list, and siblings if at root level)
    int childCount = 0;
    ASTNode *children[20]; // Increased for more children
    if (root->left) children[childCount++] = root->left;
    if (root->right) children[childCount++] = root->right;
    if (root->children) {
        ASTNode *child = root->children;
        while (child && childCount < 20) {
            children[childCount++] = child;
            child = child->next;
        }
    }
    
    // For root PROGRAM node, also include direct siblings as children
    if (level == 0 && root->nodeType == AST_PROGRAM && root->next) {
        ASTNode *sibling = root->next;
        while (sibling && childCount < 20) {
            children[childCount++] = sibling;
            sibling = sibling->next;
        }
    }
    
    // Print all children
    for (int i = 0; i < childCount; i++) {
        int childIsLast = (i == childCount - 1);
        // Mark if this is a direct child of PROGRAM (level 1 from root)
        int childIsProgramDirectChild = (level == 0 && root->nodeType == AST_PROGRAM);
        printASTToFileRecursive(children[i], level + 1, prefixStack, childIsLast, 0, childIsProgramDirectChild, file);
    }
    
    // Print siblings only if:
    // 1. Not a direct child of PROGRAM (to avoid duplicates - siblings are already collected as PROGRAM children)
    // 2. Not at root level for PROGRAM node
    if (root->next && !isProgramDirectChild && (level > 0 || root->nodeType != AST_PROGRAM)) {
        printASTToFileRecursive(root->next, level, prefixStack, isLast, 1, isProgramDirectChild, file);
    }
}

// Print AST to file
void printASTToFile(ASTNode *root, int level, FILE *file) {
    if (!root || !file) return;
    
    int prefixStack[100] = {0}; // Stack to track prefix lines
    printASTToFileRecursive(root, 0, prefixStack, 1, 0, 0, file);
}

// Free AST memory
void freeAST(ASTNode *root) {
    if (!root) return;
    
    if (root->children) {
        freeAST(root->children);
    }
    if (root->next) {
        freeAST(root->next);
    }
    
    if (root->value) {
        free(root->value);
    }
    if (root->scope) {
        free(root->scope);
    }
    free(root);
}

// Convert string to data type
DataType getDataTypeFromString(char *typeStr) {
    if (!typeStr) return TYPE_UNKNOWN;
    
    if (strcmp(typeStr, "integer") == 0) return TYPE_INTEGER;
    if (strcmp(typeStr, "float") == 0) return TYPE_FLOAT;
    if (strcmp(typeStr, "void") == 0) return TYPE_VOID;
    if (strcmp(typeStr, "class") == 0) return TYPE_CLASS;
    if (strcmp(typeStr, "array") == 0) return TYPE_ARRAY;
    
    return TYPE_UNKNOWN;
}

// Convert data type to string
char* getStringFromDataType(DataType type) {
    switch (type) {
        case TYPE_INTEGER: return "integer";
        case TYPE_FLOAT: return "float";
        case TYPE_VOID: return "void";
        case TYPE_CLASS: return "class";
        case TYPE_ARRAY: return "array";
        default: return "unknown";
    }
}

// Convert node type to string
char* getStringFromNodeType(ASTNodeType type) {
    switch (type) {
        case AST_PROGRAM: return "PROGRAM";
        case AST_CLASS_DECL: return "CLASS_DECL";
        case AST_FUNCTION_DECL: return "FUNCTION_DECL";
        case AST_ATTRIBUTE_DECL: return "ATTRIBUTE_DECL";
        case AST_VAR_DECL: return "VAR_DECL";
        case AST_PARAM_DECL: return "PARAM_DECL";
        case AST_IMPLEMENTATION: return "IMPLEMENTATION";
        case AST_STATEMENT_LIST: return "STATEMENT_LIST";
        case AST_ASSIGNMENT: return "ASSIGNMENT";
        case AST_FUNCTION_CALL: return "FUNCTION_CALL";
        case AST_IF_STATEMENT: return "IF_STATEMENT";
        case AST_WHILE_STATEMENT: return "WHILE_STATEMENT";
        case AST_RETURN_STATEMENT: return "RETURN_STATEMENT";
        case AST_READ_STATEMENT: return "READ_STATEMENT";
        case AST_WRITE_STATEMENT: return "WRITE_STATEMENT";
        case AST_EXPRESSION: return "EXPRESSION";
        case AST_BINARY_OP: return "BINARY_OP";
        case AST_UNARY_OP: return "UNARY_OP";
        case AST_IDENTIFIER: return "IDENTIFIER";
        case AST_INTEGER_LITERAL: return "INTEGER_LITERAL";
        case AST_FLOAT_LITERAL: return "FLOAT_LITERAL";
        case AST_ARRAY_ACCESS: return "ARRAY_ACCESS";
        case AST_MEMBER_ACCESS: return "MEMBER_ACCESS";
        case AST_TYPE_SPECIFIER: return "TYPE_SPECIFIER";
        default: return "UNKNOWN";
    }
}

// Convert category to string
char* getStringFromCategory(SymbolCategory category) {
    switch (category) {
        case CATEGORY_VARIABLE: return "variable";
        case CATEGORY_FUNCTION: return "function";
        case CATEGORY_CLASS: return "class";
        case CATEGORY_ATTRIBUTE: return "attribute";
        case CATEGORY_PARAMETER: return "parameter";
        case CATEGORY_LOCAL: return "local";
        default: return "unknown";
    }
}