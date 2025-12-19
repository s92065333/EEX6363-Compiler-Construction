#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include "semantic_analyzer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Target architecture: x86-64
// Register allocation scheme: Simple register pool with spill-to-stack
// Memory management: Stack-based allocation

// Available registers in x86-64
#define MAX_REGISTERS 16
#define REGISTER_COUNT 8  // Using general-purpose registers: rax, rbx, rcx, rdx, rsi, rdi, r8, r9

// Register names for x86-64
typedef enum {
    REG_RAX,   // Return value, accumulator
    REG_RBX,   // Base register
    REG_RCX,   // Counter register
    REG_RDX,   // Data register
    REG_RSI,   // Source index
    REG_RDI,   // Destination index
    REG_R8,    // General purpose
    REG_R9,    // General purpose
    REG_NONE   // No register available (spilled to stack)
} Register;

// Temporary variable entry (for spilled registers)
typedef struct TempVar {
    int tempId;                    // Unique ID for temporary
    DataType type;                 // Type of temporary
    int stackOffset;               // Offset from stack pointer (negative)
    char *label;                   // Assembly label
    struct TempVar *next;          // Next temporary in list
} TempVar;

// Function frame information
typedef struct FunctionFrame {
    char *functionName;            // Function name
    char *className;               // Class name (for member functions)
    int localVarCount;             // Number of local variables
    int paramCount;                // Number of parameters
    int totalFrameSize;            // Total size of frame (local vars + params + saved regs)
    int localVarOffset;            // Offset for local variables (negative)
    int paramOffset;               // Offset for parameters (positive, after return address)
    int isMemberFunction;          // 1 if member function, 0 if free function
    int isConstructor;              // 1 if constructor, 0 otherwise
    struct FunctionFrame *next;    // Next function frame
} FunctionFrame;

// Register pool for allocation/deallocation
typedef struct RegisterPool {
    Register registers[REGISTER_COUNT];  // Available registers
    int inUse[REGISTER_COUNT];           // 1 if register is in use, 0 otherwise
    int tempCounter;                      // Counter for temporary variables
    int labelCounter;                     // Counter for labels
    TempVar *tempVars;                    // List of temporary variables
    FunctionFrame *functionFrames;        // Stack of function frames
    FunctionFrame *currentFrame;          // Current function frame
    int stackOffset;                      // Current stack offset
} RegisterPool;

// Class instance structure (for tracking class layouts)
typedef struct ClassLayout {
    char *className;               // Class name
    int attributeCount;            // Number of attributes
    int attributeOffsets[100];     // Memory offsets for attributes
    char *attributeNames[100];     // Attribute names
    DataType attributeTypes[100];  // Attribute types
    int totalSize;                 // Total class instance size
    struct ClassLayout *next;      // Next class in list
} ClassLayout;

// Float constant entry
typedef struct FloatConstant {
    double value;
    int id;
    char *label;
    struct FloatConstant *next;
} FloatConstant;

// Code generator structure
typedef struct CodeGenerator {
    FILE *outputFile;                      // Output file for generated code
    SemanticAnalyzer *semanticAnalyzer;    // Reference to semantic analyzer
    ASTNode *ast;                          // Abstract Syntax Tree
    RegisterPool *regPool;                 // Register pool
    ClassLayout *classLayouts;             // List of class layouts
    char *currentClass;                    // Current class being processed
    int errorCount;                        // Code generation error count
    char *outputFilename;                  // Output filename
    FloatConstant *floatConstants;         // List of float constants
    int floatConstCounter;                 // Counter for float constants
} CodeGenerator;

// Function prototypes

// Register pool management
RegisterPool* createRegisterPool(void);
void freeRegisterPool(RegisterPool *pool);
Register allocateRegister(RegisterPool *pool);
Register allocateRegisterWithSpill(RegisterPool *pool, CodeGenerator *gen, DataType type);
void deallocateRegister(RegisterPool *pool, Register reg);
void spillRegister(RegisterPool *pool, Register reg, CodeGenerator *gen, DataType type);
int isRegisterAvailable(RegisterPool *pool, Register reg);
const char* getRegisterName(Register reg);
const char* getRegisterName32(Register reg);  // 32-bit version for integers/floats

// Temporary variable management
TempVar* allocateTempVar(RegisterPool *pool, DataType type);
void deallocateTempVar(RegisterPool *pool, TempVar *temp);
int getStackOffset(RegisterPool *pool);
void resetStackOffset(RegisterPool *pool);

// Function frame management
FunctionFrame* createFunctionFrame(RegisterPool *pool, char *functionName, int paramCount);
FunctionFrame* createMemberFunctionFrame(RegisterPool *pool, char *functionName, char *className, int paramCount, int isConstructor);
void pushFunctionFrame(RegisterPool *pool, FunctionFrame *frame);
FunctionFrame* popFunctionFrame(RegisterPool *pool);
void setLocalVarCount(FunctionFrame *frame, int count);

// Code generation
CodeGenerator* createCodeGenerator(SemanticAnalyzer *analyzer, ASTNode *ast, const char *outputFilename);
void freeCodeGenerator(CodeGenerator *gen);
void generateCode(CodeGenerator *gen);

// Assembly code generation functions
void emitPrologue(CodeGenerator *gen, FunctionFrame *frame);
void emitEpilogue(CodeGenerator *gen, FunctionFrame *frame);
void emitInstruction(CodeGenerator *gen, const char *fmt, ...);
void emitLabel(CodeGenerator *gen, const char *label);
void emitComment(CodeGenerator *gen, const char *comment, ...);
void emitDataSection(CodeGenerator *gen);
void emitBssSection(CodeGenerator *gen);
void emitTextSection(CodeGenerator *gen);
void emitGlobalMain(CodeGenerator *gen);

// AST node code generation
void generateNode(CodeGenerator *gen, ASTNode *node);
void generateProgram(CodeGenerator *gen, ASTNode *node);
void generateClassDecl(CodeGenerator *gen, ASTNode *node);
void generateFunctionDecl(CodeGenerator *gen, ASTNode *node);
void generateFunctionDef(CodeGenerator *gen, ASTNode *node);
void generateVariableDecl(CodeGenerator *gen, ASTNode *node);
void generateAssignment(CodeGenerator *gen, ASTNode *node);
Register generateExpression(CodeGenerator *gen, ASTNode *node);
Register generateArithExpr(CodeGenerator *gen, ASTNode *node);
Register generateTerm(CodeGenerator *gen, ASTNode *node);
Register generateFactor(CodeGenerator *gen, ASTNode *node);
void generateIfStatement(CodeGenerator *gen, ASTNode *node);
void generateWhileStatement(CodeGenerator *gen, ASTNode *node);
void generateReadStatement(CodeGenerator *gen, ASTNode *node);
void generateWriteStatement(CodeGenerator *gen, ASTNode *node);
void generateReturnStatement(CodeGenerator *gen, ASTNode *node);
void generateFunctionCall(CodeGenerator *gen, ASTNode *node);
void generateMemberAccess(CodeGenerator *gen, ASTNode *node);
void generateAttributeDecl(CodeGenerator *gen, ASTNode *node);

// Helper functions
char* generateLabel(RegisterPool *pool);
char* getVariableLocation(CodeGenerator *gen, char *varName, char *scope);
char* getMemberLocation(CodeGenerator *gen, char *objectName, char *memberName, char *scope);
void calculateMemoryOffsets(CodeGenerator *gen, FunctionFrame *frame);
ClassLayout* findClassLayout(CodeGenerator *gen, char *className);
ClassLayout* createClassLayout(CodeGenerator *gen, char *className);
SymbolEntry* lookupVariableInScope(CodeGenerator *gen, char *varName, char *scope);
void loadVariable(CodeGenerator *gen, Register reg, char *varName, char *scope, DataType type);
void storeVariable(CodeGenerator *gen, Register reg, char *varName, char *scope, DataType type);
void loadConstant(CodeGenerator *gen, Register reg, char *value, DataType type);
void loadConstantInt(CodeGenerator *gen, Register reg, int value);
void loadConstantFloat(CodeGenerator *gen, Register reg, double value);

// Binary operation code generation
Register generateBinaryOp(CodeGenerator *gen, ASTNode *node, const char *op);
Register generateAddOp(CodeGenerator *gen, Register left, Register right, DataType type);
Register generateSubOp(CodeGenerator *gen, Register left, Register right, DataType type);
Register generateMulOp(CodeGenerator *gen, Register left, Register right, DataType type);
Register generateDivOp(CodeGenerator *gen, Register left, Register right, DataType type);
Register generateRelOp(CodeGenerator *gen, ASTNode *node, const char *op);

// Type conversion
void convertType(CodeGenerator *gen, Register reg, DataType fromType, DataType toType);

#endif // CODEGEN_H

