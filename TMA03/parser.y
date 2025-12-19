%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "semantic_analyzer.h"
#include "parser.tab.h"

void yyerror(const char *s);
int yylex(void);%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "semantic_analyzer.h"
#include "parser.tab.h"

void yyerror(const char *s);
int yylex(void);

// Global AST root
ASTNode *astRoot = NULL;

// External file pointer for input
extern FILE *yyin;

%}

%union {
    int iValue;
    double fValue;
    char *sValue;
    ASTNode *astNode;
}

%token YYEOF ERROR_TOKEN

%token <iValue> INTEGER_CONSTANT
%token <fValue> FLOATING_POINT_CONSTANT
%token <sValue> IDENTIFIER

%type <astNode> program statement declaration expression

%token ELSE_TOKEN INTEGER_TOKEN SELF_TOKEN FLOAT_TOKEN ISA_TOKEN CONSTRUCT_TOKEN FUNC_TOKEN
%token PRIVATE_TOKEN THEN_TOKEN IF_TOKEN PUBLIC_TOKEN LOCAL_TOKEN IMPLEMENT_TOKEN READ_TOKEN
%token VOID_TOKEN AND_TOKEN CLASS_TOKEN OR_TOKEN RETURN_TOKEN WHILE_TOKEN ATTRIBUTE_TOKEN // FIX: Removed duplicate CLASS_TOKEN
%token WRITE_TOKEN NOT_TOKEN

%token ASSIGN_OP EQ_OP NE_OP LE_OP GE_OP ARROW

%token PLUS_OP MINUS_OP MUL_OP DIV_OP LPAREN RPAREN LBRACE RBRACE LBRACKET RBRACKET SEMICOLON COMMA DOT COLON LT_OP GT_OP

%locations

%%

program:
    /* empty */ { 
        $$ = createASTNode(AST_PROGRAM, "program", 1, 1);
        astRoot = $$;
    }
    | program statement { 
        if ($1 == NULL) {
            $$ = $2;
            astRoot = $$;
        } else {
            addSibling($1, $2);
            $$ = $1;
            astRoot = $1;
        }
    }
    ;

statement:
    declaration SEMICOLON { $$ = $1; } // Rule for declarations
    | IDENTIFIER ASSIGN_OP expression SEMICOLON { 
        $$ = createASTNode(AST_ASSIGNMENT, ":=", @2.first_line, @2.first_column);
        $$->left = createASTNode(AST_IDENTIFIER, $1, @1.first_line, @1.first_column);
        $$->right = $3;
    }
    | IF_TOKEN LPAREN expression RPAREN LBRACE program RBRACE { 
        $$ = createASTNode(AST_IF_STATEMENT, "if", @1.first_line, @1.first_column);
        $$->left = $3;  // condition
        $$->right = $6; // body
    }
    | WHILE_TOKEN LPAREN expression RPAREN LBRACE program RBRACE { 
        $$ = createASTNode(AST_WHILE_STATEMENT, "while", @1.first_line, @1.first_column);
        $$->left = $3;  // condition
        $$->right = $6; // body
    }
    | READ_TOKEN LPAREN IDENTIFIER RPAREN SEMICOLON { 
        $$ = createASTNode(AST_READ_STATEMENT, "read", @1.first_line, @1.first_column);
        $$->left = createASTNode(AST_IDENTIFIER, $3, @3.first_line, @3.first_column);
    }
    | WRITE_TOKEN LPAREN expression RPAREN SEMICOLON { 
        $$ = createASTNode(AST_WRITE_STATEMENT, "write", @1.first_line, @1.first_column);
        $$->left = $3;
    }
    | INTEGER_CONSTANT SEMICOLON { 
        $$ = createASTNode(AST_INTEGER_LITERAL, NULL, @1.first_line, @1.first_column);
        $$->value = malloc(20);
        sprintf($$->value, "%d", $1);
        $$->dataType = TYPE_INTEGER;
    }
    | FLOATING_POINT_CONSTANT SEMICOLON { 
        $$ = createASTNode(AST_FLOAT_LITERAL, NULL, @1.first_line, @1.first_column);
        $$->value = malloc(20);
        sprintf($$->value, "%f", $1);
        $$->dataType = TYPE_FLOAT;
    }
    | IDENTIFIER SEMICOLON { 
        $$ = createASTNode(AST_IDENTIFIER, $1, @1.first_line, @1.first_column);
    }
    | error SEMICOLON { yyerror("Syntax error, skipping to next statement"); $$ = NULL; }
    | SEMICOLON { $$ = NULL; } // Allow empty statements
    ;

// Rules for declarations (added in previous step, ensuring they are present)
declaration:
    INTEGER_TOKEN IDENTIFIER { 
        $$ = createASTNode(AST_VAR_DECL, "integer", @1.first_line, @1.first_column);
        $$->dataType = TYPE_INTEGER;
        $$->left = createASTNode(AST_IDENTIFIER, $2, @2.first_line, @2.first_column);
    }
    | INTEGER_TOKEN IDENTIFIER ASSIGN_OP expression { 
        $$ = createASTNode(AST_VAR_DECL, "integer", @1.first_line, @1.first_column);
        $$->dataType = TYPE_INTEGER;
        $$->left = createASTNode(AST_IDENTIFIER, $2, @2.first_line, @2.first_column);
        $$->right = $4;
    }
    | FLOAT_TOKEN IDENTIFIER { 
        $$ = createASTNode(AST_VAR_DECL, "float", @1.first_line, @1.first_column);
        $$->dataType = TYPE_FLOAT;
        $$->left = createASTNode(AST_IDENTIFIER, $2, @2.first_line, @2.first_column);
    }
    | FLOAT_TOKEN IDENTIFIER ASSIGN_OP expression { 
        $$ = createASTNode(AST_VAR_DECL, "float", @1.first_line, @1.first_column);
        $$->dataType = TYPE_FLOAT;
        $$->left = createASTNode(AST_IDENTIFIER, $2, @2.first_line, @2.first_column);
        $$->right = $4;
    }
    ;

expression:
    INTEGER_CONSTANT { 
        $$ = createASTNode(AST_INTEGER_LITERAL, NULL, @1.first_line, @1.first_column);
        $$->value = malloc(20);
        sprintf($$->value, "%d", $1);
        $$->dataType = TYPE_INTEGER;
    }
    | FLOATING_POINT_CONSTANT { 
        $$ = createASTNode(AST_FLOAT_LITERAL, NULL, @1.first_line, @1.first_column);
        $$->value = malloc(20);
        sprintf($$->value, "%f", $1);
        $$->dataType = TYPE_FLOAT;
    }
    | IDENTIFIER { 
        $$ = createASTNode(AST_IDENTIFIER, $1, @1.first_line, @1.first_column);
    }
    | expression PLUS_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "+", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression MINUS_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "-", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression MUL_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "*", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression DIV_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "/", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression EQ_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "==", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression NE_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "<>", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression LE_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "<=", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression GE_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, ">=", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression LT_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "<", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression GT_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, ">", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | LPAREN expression RPAREN { $$ = $2; }
    ;

%%

int main(int argc, char *argv[]) {
    printf("=== Semantic Analyzer for TMA 3 ===\n");
    printf("Compiler Construction - EEX6363\n");
    printf("The Open University of Sri Lanka\n\n");
    
    if (argc < 2) {
        printf("Usage: %s <input_file>\n", argv[0]);
        return 1;
    }
    
    // Open input file
    FILE *input = fopen(argv[1], "r");
    if (!input) {
        printf("Error: Cannot open file %s\n", argv[1]);
        return 1;
    }
    
    // Redirect stdin to input file
    yyin = input;
    
    printf("Parsing input file: %s\n", argv[1]);
    printf("Building Abstract Syntax Tree...\n");
    
    // Parse the input
    int result = yyparse();
    
    if (result == 0) {
        printf("Parsing completed successfully.\n");
        
        if (astRoot) {
            printf("\n=== Abstract Syntax Tree ===\n");
            printAST(astRoot, 0);
            
            // Write AST to file
            FILE *astFile = fopen("abstract_syntax_tree.txt", "w");
            if (astFile) {
                fprintf(astFile, "=== Abstract Syntax Tree ===\n");
                fprintf(astFile, "Source file: %s\n\n", argv[1]);
                printASTToFile(astRoot, 0, astFile);
                fclose(astFile);
                printf("Abstract syntax tree written to abstract_syntax_tree.txt\n");
            } else {
                fprintf(stderr, "Warning: Cannot open abstract_syntax_tree.txt for writing\n");
            }
            
            // Create semantic analyzer
            SemanticAnalyzer *analyzer = createSemanticAnalyzer(astRoot);
            
            // Perform semantic analysis
            performSemanticAnalysis(analyzer);
            
            // Generate output files
            generateSymbolTableFile(analyzer, "symbol_table.txt");
            generateErrorFile(analyzer, "semantic_errors.txt");
            
            // Print results
            printSymbolTable(analyzer);
            printErrors(analyzer);
            
            // Cleanup
            freeSemanticAnalyzer(analyzer);
        } else {
            printf("No AST generated.\n");
        }
    } else {
        printf("Parsing failed with %d errors.\n", result);
    }
    
    fclose(input);
    return result;
}

void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
}


// Global AST root
ASTNode *astRoot = NULL;

// External file pointer for input
extern FILE *yyin;

%}

%union {
    int iValue;
    double fValue;
    char *sValue;
    ASTNode *astNode;
}

%token YYEOF ERROR_TOKEN

%token <iValue> INTEGER_CONSTANT
%token <fValue> FLOATING_POINT_CONSTANT
%token <sValue> IDENTIFIER

%type <astNode> program statement declaration expression

%token ELSE_TOKEN INTEGER_TOKEN SELF_TOKEN FLOAT_TOKEN ISA_TOKEN CONSTRUCT_TOKEN FUNC_TOKEN
%token PRIVATE_TOKEN THEN_TOKEN IF_TOKEN PUBLIC_TOKEN LOCAL_TOKEN IMPLEMENT_TOKEN READ_TOKEN
%token VOID_TOKEN AND_TOKEN CLASS_TOKEN OR_TOKEN RETURN_TOKEN WHILE_TOKEN ATTRIBUTE_TOKEN // FIX: Removed duplicate CLASS_TOKEN
%token WRITE_TOKEN NOT_TOKEN

%token ASSIGN_OP EQ_OP NE_OP LE_OP GE_OP ARROW

%token PLUS_OP MINUS_OP MUL_OP DIV_OP LPAREN RPAREN LBRACE RBRACE LBRACKET RBRACKET SEMICOLON COMMA DOT COLON LT_OP GT_OP

%locations

%%

program:
    /* empty */ { 
        $$ = createASTNode(AST_PROGRAM, "program", 1, 1);
        astRoot = $$;
    }
    | program statement { 
        if ($1 == NULL) {
            $$ = $2;
            astRoot = $$;
        } else {
            addSibling($1, $2);
            $$ = $1;
            astRoot = $1;
        }
    }
    ;

statement:
    declaration SEMICOLON { $$ = $1; } // Rule for declarations
    | IDENTIFIER ASSIGN_OP expression SEMICOLON { 
        $$ = createASTNode(AST_ASSIGNMENT, ":=", @2.first_line, @2.first_column);
        $$->left = createASTNode(AST_IDENTIFIER, $1, @1.first_line, @1.first_column);
        $$->right = $3;
    }
    | IF_TOKEN LPAREN expression RPAREN LBRACE program RBRACE { 
        $$ = createASTNode(AST_IF_STATEMENT, "if", @1.first_line, @1.first_column);
        $$->left = $3;  // condition
        $$->right = $6; // body
    }
    | WHILE_TOKEN LPAREN expression RPAREN LBRACE program RBRACE { 
        $$ = createASTNode(AST_WHILE_STATEMENT, "while", @1.first_line, @1.first_column);
        $$->left = $3;  // condition
        $$->right = $6; // body
    }
    | READ_TOKEN LPAREN IDENTIFIER RPAREN SEMICOLON { 
        $$ = createASTNode(AST_READ_STATEMENT, "read", @1.first_line, @1.first_column);
        $$->left = createASTNode(AST_IDENTIFIER, $3, @3.first_line, @3.first_column);
    }
    | WRITE_TOKEN LPAREN expression RPAREN SEMICOLON { 
        $$ = createASTNode(AST_WRITE_STATEMENT, "write", @1.first_line, @1.first_column);
        $$->left = $3;
    }
    | INTEGER_CONSTANT SEMICOLON { 
        $$ = createASTNode(AST_INTEGER_LITERAL, NULL, @1.first_line, @1.first_column);
        $$->value = malloc(20);
        sprintf($$->value, "%d", $1);
        $$->dataType = TYPE_INTEGER;
    }
    | FLOATING_POINT_CONSTANT SEMICOLON { 
        $$ = createASTNode(AST_FLOAT_LITERAL, NULL, @1.first_line, @1.first_column);
        $$->value = malloc(20);
        sprintf($$->value, "%f", $1);
        $$->dataType = TYPE_FLOAT;
    }
    | IDENTIFIER SEMICOLON { 
        $$ = createASTNode(AST_IDENTIFIER, $1, @1.first_line, @1.first_column);
    }
    | error SEMICOLON { yyerror("Syntax error, skipping to next statement"); $$ = NULL; }
    | SEMICOLON { $$ = NULL; } // Allow empty statements
    ;

// Rules for declarations (added in previous step, ensuring they are present)
declaration:
    INTEGER_TOKEN IDENTIFIER { 
        $$ = createASTNode(AST_VAR_DECL, "integer", @1.first_line, @1.first_column);
        $$->dataType = TYPE_INTEGER;
        $$->left = createASTNode(AST_IDENTIFIER, $2, @2.first_line, @2.first_column);
    }
    | INTEGER_TOKEN IDENTIFIER ASSIGN_OP expression { 
        $$ = createASTNode(AST_VAR_DECL, "integer", @1.first_line, @1.first_column);
        $$->dataType = TYPE_INTEGER;
        $$->left = createASTNode(AST_IDENTIFIER, $2, @2.first_line, @2.first_column);
        $$->right = $4;
    }
    | FLOAT_TOKEN IDENTIFIER { 
        $$ = createASTNode(AST_VAR_DECL, "float", @1.first_line, @1.first_column);
        $$->dataType = TYPE_FLOAT;
        $$->left = createASTNode(AST_IDENTIFIER, $2, @2.first_line, @2.first_column);
    }
    | FLOAT_TOKEN IDENTIFIER ASSIGN_OP expression { 
        $$ = createASTNode(AST_VAR_DECL, "float", @1.first_line, @1.first_column);
        $$->dataType = TYPE_FLOAT;
        $$->left = createASTNode(AST_IDENTIFIER, $2, @2.first_line, @2.first_column);
        $$->right = $4;
    }
    ;

expression:
    INTEGER_CONSTANT { 
        $$ = createASTNode(AST_INTEGER_LITERAL, NULL, @1.first_line, @1.first_column);
        $$->value = malloc(20);
        sprintf($$->value, "%d", $1);
        $$->dataType = TYPE_INTEGER;
    }
    | FLOATING_POINT_CONSTANT { 
        $$ = createASTNode(AST_FLOAT_LITERAL, NULL, @1.first_line, @1.first_column);
        $$->value = malloc(20);
        sprintf($$->value, "%f", $1);
        $$->dataType = TYPE_FLOAT;
    }
    | IDENTIFIER { 
        $$ = createASTNode(AST_IDENTIFIER, $1, @1.first_line, @1.first_column);
    }
    | expression PLUS_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "+", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression MINUS_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "-", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression MUL_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "*", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression DIV_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "/", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression EQ_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "==", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression NE_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "<>", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression LE_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "<=", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression GE_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, ">=", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression LT_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, "<", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | expression GT_OP expression { 
        $$ = createASTNode(AST_BINARY_OP, ">", @2.first_line, @2.first_column);
        $$->left = $1;
        $$->right = $3;
    }
    | LPAREN expression RPAREN { $$ = $2; }
    ;

%%

int main(int argc, char *argv[]) {
    printf("=== Semantic Analyzer for TMA 3 ===\n");
    printf("Compiler Construction - EEX6363\n");
    printf("The Open University of Sri Lanka\n\n");
    
    if (argc < 2) {
        printf("Usage: %s <input_file>\n", argv[0]);
        return 1;
    }
    
    // Open input file
    FILE *input = fopen(argv[1], "r");
    if (!input) {
        printf("Error: Cannot open file %s\n", argv[1]);
        return 1;
    }
    
    // Redirect stdin to input file
    yyin = input;
    
    printf("Parsing input file: %s\n", argv[1]);
    printf("Building Abstract Syntax Tree...\n");
    
    // Parse the input
    int result = yyparse();
    
    if (result == 0) {
        printf("Parsing completed successfully.\n");
        
        if (astRoot) {
            printf("\n=== Abstract Syntax Tree ===\n");
            printAST(astRoot, 0);
            
            // Create semantic analyzer
            SemanticAnalyzer *analyzer = createSemanticAnalyzer(astRoot);
            
            // Perform semantic analysis
            performSemanticAnalysis(analyzer);
            
            // Generate output files
            generateSymbolTableFile(analyzer, "symbol_table.txt");
            generateErrorFile(analyzer, "semantic_errors.txt");
            
            // Print results
            printSymbolTable(analyzer);
            printErrors(analyzer);
            
            // Cleanup
            freeSemanticAnalyzer(analyzer);
        } else {
            printf("No AST generated.\n");
        }
    } else {
        printf("Parsing failed with %d errors.\n", result);
    }
    
    fclose(input);
    return result;
}

void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
}

