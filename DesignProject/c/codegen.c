#include "codegen.h"
#include <stdarg.h>
#include <math.h>

// ============================================================================
// Register Pool Management
// ============================================================================

RegisterPool* createRegisterPool(void) {
    RegisterPool *pool = (RegisterPool*)malloc(sizeof(RegisterPool));
    if (!pool) {
        fprintf(stderr, "Memory allocation error for register pool\n");
        exit(1);
    }
    
    // Initialize registers (in order of preference)
    pool->registers[0] = REG_RAX;
    pool->registers[1] = REG_RBX;
    pool->registers[2] = REG_RCX;
    pool->registers[3] = REG_RDX;
    pool->registers[4] = REG_RSI;
    pool->registers[5] = REG_RDI;
    pool->registers[6] = REG_R8;
    pool->registers[7] = REG_R9;
    
    // Initialize all registers as available
    for (int i = 0; i < REGISTER_COUNT; i++) {
        pool->inUse[i] = 0;
    }
    
    pool->tempCounter = 0;
    pool->labelCounter = 0;
    pool->tempVars = NULL;
    pool->functionFrames = NULL;
    pool->currentFrame = NULL;
    pool->stackOffset = 0;
    
    return pool;
}

void freeRegisterPool(RegisterPool *pool) {
    if (!pool) return;
    
    // Free temporary variables
    TempVar *temp = pool->tempVars;
    while (temp) {
        TempVar *next = temp->next;
        if (temp->label) free(temp->label);
        free(temp);
        temp = next;
    }
    
    // Free function frames
    FunctionFrame *frame = pool->functionFrames;
    while (frame) {
        FunctionFrame *next = frame->next;
        if (frame->functionName) free(frame->functionName);
        free(frame);
        frame = next;
    }
    
    free(pool);
}

// Spill register to stack
void spillRegister(RegisterPool *pool, Register reg, CodeGenerator *gen, DataType type) {
    TempVar *temp = allocateTempVar(pool, type);
    
    // Store register value to temporary on stack
    char location[50];
    sprintf(location, "[rbp%d]", temp->stackOffset);
    
    if (type == TYPE_INTEGER) {
        fprintf(gen->outputFile, "    mov %s, %s\n", location, getRegisterName32(reg));
    } else if (type == TYPE_FLOAT) {
        fprintf(gen->outputFile, "    movd xmm0, %s\n", getRegisterName32(reg));
        fprintf(gen->outputFile, "    movss %s, xmm0\n", location);
    }
    
    // Mark register as free
    deallocateRegister(pool, reg);
}

Register allocateRegister(RegisterPool *pool) {
    // Simple allocation: find first available register
    for (int i = 0; i < REGISTER_COUNT; i++) {
        if (!pool->inUse[i]) {
            pool->inUse[i] = 1;
            return pool->registers[i];
        }
    }
    
    // No register available - need to spill to stack
    return REG_NONE;
}

// Allocate register with spilling if needed
Register allocateRegisterWithSpill(RegisterPool *pool, CodeGenerator *gen, DataType type) {
    Register reg = allocateRegister(pool);
    
    if (reg == REG_NONE) {
        // Spill the least recently used register (simplified: use first used register)
        for (int i = 0; i < REGISTER_COUNT; i++) {
            if (pool->inUse[i]) {
                spillRegister(pool, pool->registers[i], gen, type);
                reg = allocateRegister(pool);
                break;
            }
        }
    }
    
    return reg;
}

void deallocateRegister(RegisterPool *pool, Register reg) {
    if (reg == REG_NONE) return;
    
    for (int i = 0; i < REGISTER_COUNT; i++) {
        if (pool->registers[i] == reg) {
            pool->inUse[i] = 0;
            return;
        }
    }
}

int isRegisterAvailable(RegisterPool *pool, Register reg) {
    if (reg == REG_NONE) return 0;
    
    for (int i = 0; i < REGISTER_COUNT; i++) {
        if (pool->registers[i] == reg) {
            return !pool->inUse[i];
        }
    }
    return 0;
}

const char* getRegisterName(Register reg) {
    switch (reg) {
        case REG_RAX: return "rax";
        case REG_RBX: return "rbx";
        case REG_RCX: return "rcx";
        case REG_RDX: return "rdx";
        case REG_RSI: return "rsi";
        case REG_RDI: return "rdi";
        case REG_R8:  return "r8";
        case REG_R9:  return "r9";
        case REG_NONE: return "NONE";
        default: return "UNKNOWN";
    }
}

const char* getRegisterName32(Register reg) {
    switch (reg) {
        case REG_RAX: return "eax";
        case REG_RBX: return "ebx";
        case REG_RCX: return "ecx";
        case REG_RDX: return "edx";
        case REG_RSI: return "esi";
        case REG_RDI: return "edi";
        case REG_R8:  return "r8d";
        case REG_R9:  return "r9d";
        case REG_NONE: return "NONE";
        default: return "UNKNOWN";
    }
}

// ============================================================================
// Temporary Variable Management
// ============================================================================

TempVar* allocateTempVar(RegisterPool *pool, DataType type) {
    TempVar *temp = (TempVar*)malloc(sizeof(TempVar));
    if (!temp) {
        fprintf(stderr, "Memory allocation error for temporary variable\n");
        exit(1);
    }
    
    temp->tempId = pool->tempCounter++;
    temp->type = type;
    temp->stackOffset = pool->stackOffset;
    
    // Allocate space on stack (8 bytes for alignment)
    int size = (type == TYPE_FLOAT) ? 8 : 4;  // floats use 8 bytes, integers use 4
    pool->stackOffset -= size;
    
    // Generate label
    temp->label = (char*)malloc(20);
    sprintf(temp->label, "temp_%d", temp->tempId);
    
    temp->next = pool->tempVars;
    pool->tempVars = temp;
    
    return temp;
}

void deallocateTempVar(RegisterPool *pool, TempVar *temp) {
    // In a more sophisticated implementation, we could reuse temp slots
    // For now, we just keep them until function end
    (void)pool;  // Unused parameter
    (void)temp;
}

int getStackOffset(RegisterPool *pool) {
    return pool->stackOffset;
}

void resetStackOffset(RegisterPool *pool) {
    pool->stackOffset = 0;
    pool->tempCounter = 0;
    
    // Free temporary variables
    TempVar *temp = pool->tempVars;
    while (temp) {
        TempVar *next = temp->next;
        if (temp->label) free(temp->label);
        free(temp);
        temp = next;
    }
    pool->tempVars = NULL;
}

// ============================================================================
// Function Frame Management
// ============================================================================

FunctionFrame* createFunctionFrame(RegisterPool *pool, char *functionName, int paramCount) {
    FunctionFrame *frame = (FunctionFrame*)malloc(sizeof(FunctionFrame));
    if (!frame) {
        fprintf(stderr, "Memory allocation error for function frame\n");
        exit(1);
    }
    
    frame->functionName = strdup(functionName);
    frame->className = NULL;
    frame->localVarCount = 0;
    frame->paramCount = paramCount;
    frame->totalFrameSize = 0;
    frame->isMemberFunction = 0;
    frame->isConstructor = 0;
    
    // Parameters come after return address (8 bytes)
    // Each parameter is 8 bytes (x86-64 calling convention)
    frame->paramOffset = 16;  // Skip return address (8) + saved rbp (8)
    
    // Local variables start at negative offsets from rbp
    frame->localVarOffset = -8;
    
    frame->next = NULL;
    
    return frame;
}

// Create function frame for member function
FunctionFrame* createMemberFunctionFrame(RegisterPool *pool, char *functionName, char *className, int paramCount, int isConstructor) {
    FunctionFrame *frame = createFunctionFrame(pool, functionName, paramCount);
    frame->className = className ? strdup(className) : NULL;
    frame->isMemberFunction = 1;
    frame->isConstructor = isConstructor;
    
    // Member functions receive 'self' as first parameter (implicit)
    // Adjust parameter offset to account for self
    frame->paramOffset = 16;  // Return address + saved rbp
    // Note: self would be at [rbp+16] as first parameter
    
    return frame;
}

void pushFunctionFrame(RegisterPool *pool, FunctionFrame *frame) {
    frame->next = pool->currentFrame;
    pool->currentFrame = frame;
}

FunctionFrame* popFunctionFrame(RegisterPool *pool) {
    FunctionFrame *frame = pool->currentFrame;
    if (frame) {
        pool->currentFrame = frame->next;
    }
    return frame;
}

void setLocalVarCount(FunctionFrame *frame, int count) {
    frame->localVarCount = count;
    // Calculate frame size: local vars + saved registers + return address
    // Each local var is 8 bytes (aligned)
    frame->totalFrameSize = count * 8 + 16;  // 16 for saved rbp + return address
}

// ============================================================================
// Code Generator Core
// ============================================================================

CodeGenerator* createCodeGenerator(SemanticAnalyzer *analyzer, ASTNode *ast, const char *outputFilename) {
    CodeGenerator *gen = (CodeGenerator*)malloc(sizeof(CodeGenerator));
    if (!gen) {
        fprintf(stderr, "Memory allocation error for code generator\n");
        exit(1);
    }
    
    gen->semanticAnalyzer = analyzer;
    gen->ast = ast;
    gen->regPool = createRegisterPool();
    gen->errorCount = 0;
    gen->outputFilename = strdup(outputFilename);
    gen->classLayouts = NULL;
    gen->currentClass = NULL;
    gen->floatConstants = NULL;
    gen->floatConstCounter = 0;
    
    // Open output file
    gen->outputFile = fopen(outputFilename, "w");
    if (!gen->outputFile) {
        fprintf(stderr, "Cannot open output file %s for writing\n", outputFilename);
        free(gen->outputFilename);
        freeRegisterPool(gen->regPool);
        free(gen);
        return NULL;
    }
    
    return gen;
}

void freeCodeGenerator(CodeGenerator *gen) {
    if (!gen) return;
    
    if (gen->outputFile) fclose(gen->outputFile);
    if (gen->outputFilename) free(gen->outputFilename);
    
    // Free class layouts
    ClassLayout *layout = gen->classLayouts;
    while (layout) {
        ClassLayout *next = layout->next;
        if (layout->className) free(layout->className);
        for (int i = 0; i < layout->attributeCount; i++) {
            if (layout->attributeNames[i]) free(layout->attributeNames[i]);
        }
        free(layout);
        layout = next;
    }
    
    if (gen->currentClass) free(gen->currentClass);
    freeRegisterPool(gen->regPool);
    free(gen);
}

// ============================================================================
// Assembly Code Generation Helpers
// ============================================================================

void emitInstruction(CodeGenerator *gen, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    fprintf(gen->outputFile, "    ");
    vfprintf(gen->outputFile, fmt, args);
    fprintf(gen->outputFile, "\n");
    va_end(args);
}

void emitLabel(CodeGenerator *gen, const char *label) {
    fprintf(gen->outputFile, "%s:\n", label);
}

void emitComment(CodeGenerator *gen, const char *comment, ...) {
    va_list args;
    va_start(args, comment);
    fprintf(gen->outputFile, "    ; ");
    vfprintf(gen->outputFile, comment, args);
    fprintf(gen->outputFile, "\n");
    va_end(args);
}

void emitDataSection(CodeGenerator *gen) {
    fprintf(gen->outputFile, "section .data\n");
    // Format strings for I/O
    fprintf(gen->outputFile, "    format_int db \"%%d\", 0\n");
    fprintf(gen->outputFile, "    format_float db \"%%f\", 0\n");
    fprintf(gen->outputFile, "    format_int_out db \"%%d\", 10, 0\n");  // %d with newline
    fprintf(gen->outputFile, "    format_float_out db \"%%f\", 10, 0\n");  // %f with newline
    // Note: Float constants will be emitted after code generation
}

void emitBssSection(CodeGenerator *gen) {
    fprintf(gen->outputFile, "section .bss\n");
}

void emitTextSection(CodeGenerator *gen) {
    fprintf(gen->outputFile, "section .text\n");
    fprintf(gen->outputFile, "    global _start\n");
    fprintf(gen->outputFile, "    extern printf\n");
    fprintf(gen->outputFile, "    extern scanf\n");
}

void emitGlobalMain(CodeGenerator *gen) {
    emitLabel(gen, "_start");
}

void emitPrologue(CodeGenerator *gen, FunctionFrame *frame) {
    if (!frame) return;
    
    emitComment(gen, "Function prologue");
    emitInstruction(gen, "push rbp");
    emitInstruction(gen, "mov rbp, rsp");
    
    // Allocate space for local variables
    if (frame->localVarCount > 0) {
        int frameSize = frame->localVarCount * 8;
        emitInstruction(gen, "sub rsp, %d", frameSize);
    }
    
    // Save callee-saved registers if needed
    // For simplicity, we'll use caller-saved registers
}

void emitEpilogue(CodeGenerator *gen, FunctionFrame *frame) {
    if (!frame) return;
    
    emitComment(gen, "Function epilogue");
    
    // Restore stack
    if (frame->localVarCount > 0) {
        int frameSize = frame->localVarCount * 8;
        emitInstruction(gen, "add rsp, %d", frameSize);
    }
    
    emitInstruction(gen, "pop rbp");
    emitInstruction(gen, "ret");
}

// ============================================================================
// Variable Location and Loading
// ============================================================================

SymbolEntry* lookupVariableInScope(CodeGenerator *gen, char *varName, char *scope) {
    // If scope is NULL or empty, use "global"
    if (!scope || strlen(scope) == 0) {
        scope = "global";
    }
    SymbolEntry *entry = lookupSymbolInScope(gen->semanticAnalyzer, varName, scope);
    // If not found in specified scope, try global scope
    if (!entry && strcmp(scope, "global") != 0) {
        entry = lookupSymbolInScope(gen->semanticAnalyzer, varName, "global");
    }
    return entry;
}

// Calculate and assign memory offsets for variables in current function
void calculateMemoryOffsets(CodeGenerator *gen, FunctionFrame *frame) {
    if (!frame || !gen) return;
    
    int currentOffset = -8;  // Start from -8 (skip saved rbp)
    int varSize;
    
    // Calculate offsets for all variables in current scope
    for (int i = 0; i < gen->semanticAnalyzer->symbolCount; i++) {
        SymbolEntry *entry = &gen->semanticAnalyzer->symbolTable[i];
        
        // Only process variables in current function scope
        if (entry->category == CATEGORY_VARIABLE || 
            entry->category == CATEGORY_LOCAL ||
            entry->category == CATEGORY_PARAMETER) {
            
            if (strcmp(entry->scope, frame->functionName) == 0 ||
                strcmp(entry->scope, "global") == 0) {
                
                // Calculate size based on type
                if (entry->type == TYPE_INTEGER) {
                    varSize = 4;  // 32-bit integer
                } else if (entry->type == TYPE_FLOAT) {
                    varSize = 8;  // 64-bit float
                } else {
                    varSize = 8;  // Default alignment
                }
                
                // For parameters, use positive offset
                if (entry->category == CATEGORY_PARAMETER) {
                    entry->memoryOffset = frame->paramOffset;
                    frame->paramOffset += 8;  // Parameters are 8 bytes (x86-64)
                } else {
                    // Local variables use negative offset
                    entry->memoryOffset = currentOffset;
                    currentOffset -= varSize;
                    // Align to 8 bytes
                    currentOffset = (currentOffset / 8) * 8;
                }
            }
        }
    }
    
    // Update frame with local variable count
    // Calculate how many 8-byte slots we need
    int totalLocalSize = (-currentOffset - 8);
    frame->localVarCount = (totalLocalSize + 7) / 8;  // Round up to nearest 8-byte boundary
    if (frame->localVarCount < 0) frame->localVarCount = 0;
}

// Class layout management
ClassLayout* createClassLayout(CodeGenerator *gen, char *className) {
    ClassLayout *layout = (ClassLayout*)malloc(sizeof(ClassLayout));
    if (!layout) {
        fprintf(stderr, "Memory allocation error for class layout\n");
        return NULL;
    }
    
    layout->className = strdup(className);
    layout->attributeCount = 0;
    layout->totalSize = 0;
    
    // Initialize arrays
    for (int i = 0; i < 100; i++) {
        layout->attributeNames[i] = NULL;
        layout->attributeOffsets[i] = 0;
        layout->attributeTypes[i] = TYPE_UNKNOWN;
    }
    
    // Add to list
    layout->next = gen->classLayouts;
    gen->classLayouts = layout;
    
    return layout;
}

ClassLayout* findClassLayout(CodeGenerator *gen, char *className) {
    if (!className || !gen) return NULL;
    
    ClassLayout *layout = gen->classLayouts;
    while (layout) {
        if (layout->className && strcmp(layout->className, className) == 0) {
            return layout;
        }
        layout = layout->next;
    }
    return NULL;
}

// Get memory location for class member (attribute)
char* getMemberLocation(CodeGenerator *gen, char *objectName, char *memberName, char *scope) {
    // Lookup object variable
    SymbolEntry *objectEntry = lookupVariableInScope(gen, objectName, scope);
    if (!objectEntry) {
        gen->errorCount++;
        return NULL;
    }
    
    // Get class name from object's type
    // In a full implementation, we'd check objectEntry->type for TYPE_CLASS
    // and get the class name from symbol table
    
    // For now, try to find class from current context
    ClassLayout *layout = NULL;
    if (gen->currentClass) {
        layout = findClassLayout(gen, gen->currentClass);
    } else if (objectEntry->className) {
        layout = findClassLayout(gen, objectEntry->className);
    }
    
    if (!layout) {
        gen->errorCount++;
        emitComment(gen, "ERROR: Class layout not found");
        return NULL;
    }
    
    // Find member in class layout
    int memberOffset = -1;
    for (int i = 0; i < layout->attributeCount; i++) {
        if (layout->attributeNames[i] && strcmp(layout->attributeNames[i], memberName) == 0) {
            memberOffset = layout->attributeOffsets[i];
            break;
        }
    }
    
    if (memberOffset < 0) {
        gen->errorCount++;
        emitComment(gen, "ERROR: Member not found in class");
        return NULL;
    }
    
    // Get object location and add member offset
    static char location[150];
    char *objectLoc = getVariableLocation(gen, objectName, scope);
    if (!objectLoc) {
        return NULL;
    }
    
    // Format: [object_address + member_offset]
    // For now, simplified to [rbp+offset] format
    sprintf(location, "[%s+%d]", objectLoc, memberOffset);
    
    return location;
}

char* getVariableLocation(CodeGenerator *gen, char *varName, char *scope) {
    SymbolEntry *entry = lookupVariableInScope(gen, varName, scope);
    if (!entry) {
        // Generate error
        char errorMsg[200];
        sprintf(errorMsg, "Variable '%s' not found in scope '%s'", varName, scope);
        if (gen->outputFile) {
            fprintf(gen->outputFile, "    ; ERROR: %s\n", errorMsg);
        }
        gen->errorCount++;
        return NULL;
    }
    
    // Use a static buffer (in production, use dynamic allocation)
    static char location[100];
    
    // Check if variable is in a register
    if (entry->isInRegister) {
        sprintf(location, "%s", getRegisterName(entry->registerId));
        return location;
    }
    
    // Use memory offset from symbol table
    // Recalculate if needed (check if frame exists and offset might need recalculation)
    if (gen->regPool->currentFrame) {
        // Recalculate to ensure offsets are set
        calculateMemoryOffsets(gen, gen->regPool->currentFrame);
    }
    
    if (entry->memoryOffset > 0) {
        // Parameter or global (positive offset or address)
        sprintf(location, "[rbp+%d]", entry->memoryOffset);
    } else {
        // Local variable (negative offset)
        sprintf(location, "[rbp%d]", entry->memoryOffset);  // negative already, so no minus sign
    }
    
    return location;
}

void loadVariable(CodeGenerator *gen, Register reg, char *varName, char *scope, DataType type) {
    // Handle NULL or empty scope
    if (!scope || strlen(scope) == 0) {
        scope = "global";
    }
    
    SymbolEntry *entry = lookupVariableInScope(gen, varName, scope);
    if (!entry) {
        emitComment(gen, "ERROR: Variable '%s' not found in scope '%s'", varName, scope);
        gen->errorCount++;
        return;
    }
    
    // Use the type from symbol table if type is unknown
    if (type == TYPE_UNKNOWN && entry->type != TYPE_UNKNOWN) {
        type = entry->type;
    }
    
    // Update entry to track register usage
    entry->isInRegister = 1;
    entry->registerId = reg;
    
    char *location = getVariableLocation(gen, varName, scope);
    if (!location) {
        return;  // Error already reported
    }
    
    if (type == TYPE_INTEGER) {
        emitInstruction(gen, "mov %s, %s", getRegisterName32(reg), location);
    } else if (type == TYPE_FLOAT) {
        // For floats, use movss (move scalar single-precision)
        emitInstruction(gen, "movss xmm0, %s", location);
        // Convert to integer register for simplicity (in real implementation, use xmm registers)
        emitInstruction(gen, "movd %s, xmm0", getRegisterName32(reg));
    }
}

void storeVariable(CodeGenerator *gen, Register reg, char *varName, char *scope, DataType type) {
    // Handle NULL or empty scope
    if (!scope || strlen(scope) == 0) {
        scope = "global";
    }
    
    SymbolEntry *entry = lookupVariableInScope(gen, varName, scope);
    if (!entry) {
        emitComment(gen, "ERROR: Variable '%s' not found in scope '%s'", varName, scope);
        gen->errorCount++;
        return;
    }
    
    // Use the type from symbol table if type is unknown
    if (type == TYPE_UNKNOWN && entry->type != TYPE_UNKNOWN) {
        type = entry->type;
    }
    
    // Mark variable as no longer in register (since we're storing it)
    entry->isInRegister = 0;
    entry->registerId = -1;
    
    char *location = getVariableLocation(gen, varName, scope);
    if (!location) {
        return;  // Error already reported
    }
    
    if (type == TYPE_INTEGER) {
        emitInstruction(gen, "mov %s, %s", location, getRegisterName32(reg));
    } else if (type == TYPE_FLOAT) {
        emitInstruction(gen, "movd xmm0, %s", getRegisterName32(reg));
        emitInstruction(gen, "movss %s, xmm0", location);
    }
}

void loadConstantInt(CodeGenerator *gen, Register reg, int value) {
    emitInstruction(gen, "mov %s, %d", getRegisterName32(reg), value);
}

void loadConstantFloat(CodeGenerator *gen, Register reg, double value) {
    // Check if this float constant already exists (use tolerance for comparison)
    FloatConstant *fc = gen->floatConstants;
    int constId = -1;
    double tolerance = 0.000001;
    while (fc) {
        if (fabs(fc->value - value) < tolerance) {
            constId = fc->id;
            break;
        }
        fc = fc->next;
    }
    
    // If not found, create a new float constant
    if (constId == -1) {
        FloatConstant *newFc = (FloatConstant*)malloc(sizeof(FloatConstant));
        newFc->value = value;
        newFc->id = gen->floatConstCounter++;
        newFc->label = NULL;
        newFc->next = gen->floatConstants;
        gen->floatConstants = newFc;
        constId = newFc->id;
    }
    
    // Load float constant into xmm register, then move to general register
    emitInstruction(gen, "movss xmm0, dword [float_const_%d]", constId);
    emitInstruction(gen, "movd %s, xmm0", getRegisterName32(reg));
}

void loadConstant(CodeGenerator *gen, Register reg, char *value, DataType type) {
    if (type == TYPE_INTEGER) {
        int intValue = atoi(value);
        loadConstantInt(gen, reg, intValue);
    } else if (type == TYPE_FLOAT) {
        double floatValue = atof(value);
        loadConstantFloat(gen, reg, floatValue);
    }
}

// ============================================================================
// Label Generation
// ============================================================================

char* generateLabel(RegisterPool *pool) {
    char *label = (char*)malloc(20);
    sprintf(label, "L%d", pool->labelCounter++);
    return label;
}

// ============================================================================
// Binary Operation Code Generation
// ============================================================================

Register generateAddOp(CodeGenerator *gen, Register left, Register right, DataType type) {
    Register result = allocateRegister(gen->regPool);
    if (result == REG_NONE) {
        // Spill to stack
        allocateTempVar(gen->regPool, type);
        result = REG_RAX;  // Use rax as temporary
    }
    
    if (type == TYPE_INTEGER) {
        emitInstruction(gen, "mov %s, %s", getRegisterName32(result), getRegisterName32(left));
        emitInstruction(gen, "add %s, %s", getRegisterName32(result), getRegisterName32(right));
    } else {
        // Float addition
        emitInstruction(gen, "movd xmm0, %s", getRegisterName32(left));
        emitInstruction(gen, "movd xmm1, %s", getRegisterName32(right));
        emitInstruction(gen, "addss xmm0, xmm1");
        emitInstruction(gen, "movd %s, xmm0", getRegisterName32(result));
    }
    
    deallocateRegister(gen->regPool, left);
    deallocateRegister(gen->regPool, right);
    
    return result;
}

Register generateSubOp(CodeGenerator *gen, Register left, Register right, DataType type) {
    Register result = allocateRegister(gen->regPool);
    if (result == REG_NONE) {
        result = REG_RAX;
    }
    
    if (type == TYPE_INTEGER) {
        emitInstruction(gen, "mov %s, %s", getRegisterName32(result), getRegisterName32(left));
        emitInstruction(gen, "sub %s, %s", getRegisterName32(result), getRegisterName32(right));
    } else {
        emitInstruction(gen, "movd xmm0, %s", getRegisterName32(left));
        emitInstruction(gen, "movd xmm1, %s", getRegisterName32(right));
        emitInstruction(gen, "subss xmm0, xmm1");
        emitInstruction(gen, "movd %s, xmm0", getRegisterName32(result));
    }
    
    deallocateRegister(gen->regPool, left);
    deallocateRegister(gen->regPool, right);
    
    return result;
}

Register generateMulOp(CodeGenerator *gen, Register left, Register right, DataType type) {
    Register result = allocateRegister(gen->regPool);
    if (result == REG_NONE) {
        result = REG_RAX;
    }
    
    if (type == TYPE_INTEGER) {
        emitInstruction(gen, "mov %s, %s", getRegisterName32(result), getRegisterName32(left));
        emitInstruction(gen, "imul %s, %s", getRegisterName32(result), getRegisterName32(right));
    } else {
        emitInstruction(gen, "movd xmm0, %s", getRegisterName32(left));
        emitInstruction(gen, "movd xmm1, %s", getRegisterName32(right));
        emitInstruction(gen, "mulss xmm0, xmm1");
        emitInstruction(gen, "movd %s, xmm0", getRegisterName32(result));
    }
    
    deallocateRegister(gen->regPool, left);
    deallocateRegister(gen->regPool, right);
    
    return result;
}

Register generateDivOp(CodeGenerator *gen, Register left, Register right, DataType type) {
    Register result = allocateRegister(gen->regPool);
    if (result == REG_NONE) {
        result = REG_RAX;
    }
    
    if (type == TYPE_INTEGER) {
        emitInstruction(gen, "mov %s, %s", getRegisterName32(result), getRegisterName32(left));
        emitInstruction(gen, "cdq");  // Sign extend eax to edx:eax
        emitInstruction(gen, "idiv %s", getRegisterName32(right));
    } else {
        emitInstruction(gen, "movd xmm0, %s", getRegisterName32(left));
        emitInstruction(gen, "movd xmm1, %s", getRegisterName32(right));
        emitInstruction(gen, "divss xmm0, xmm1");
        emitInstruction(gen, "movd %s, xmm0", getRegisterName32(result));
    }
    
    deallocateRegister(gen->regPool, left);
    deallocateRegister(gen->regPool, right);
    
    return result;
}

Register generateRelOp(CodeGenerator *gen, ASTNode *node, const char *op) {
    // Generate code for comparison
    // For simplicity, we'll use a single register and set flags
    Register leftReg = generateArithExpr(gen, node->left);
    Register rightReg = generateArithExpr(gen, node->right);
    
    Register result = allocateRegister(gen->regPool);
    if (result == REG_NONE) {
        result = REG_RAX;
    }
    
    DataType type = (node->left->dataType == TYPE_FLOAT || node->right->dataType == TYPE_FLOAT) 
                    ? TYPE_FLOAT : TYPE_INTEGER;
    
    // Compare
    if (type == TYPE_INTEGER) {
        emitInstruction(gen, "cmp %s, %s", getRegisterName32(leftReg), getRegisterName32(rightReg));
    } else {
        emitInstruction(gen, "movd xmm0, %s", getRegisterName32(leftReg));
        emitInstruction(gen, "movd xmm1, %s", getRegisterName32(rightReg));
        emitInstruction(gen, "comiss xmm0, xmm1");
    }
    
    // Set result based on comparison
    if (strcmp(op, "==") == 0 || strcmp(op, "=") == 0) {
        emitInstruction(gen, "sete al");
    } else if (strcmp(op, "<>") == 0 || strcmp(op, "!=") == 0) {
        emitInstruction(gen, "setne al");
    } else if (strcmp(op, "<") == 0) {
        emitInstruction(gen, "setl al");
    } else if (strcmp(op, ">") == 0) {
        emitInstruction(gen, "setg al");
    } else if (strcmp(op, "<=") == 0) {
        emitInstruction(gen, "setle al");
    } else if (strcmp(op, ">=") == 0) {
        emitInstruction(gen, "setge al");
    }
    
    emitInstruction(gen, "movzx %s, al", getRegisterName32(result));
    
    deallocateRegister(gen->regPool, leftReg);
    deallocateRegister(gen->regPool, rightReg);
    
    return result;
}

// ============================================================================
// AST Node Code Generation
// ============================================================================

Register generateFactor(CodeGenerator *gen, ASTNode *node) {
    if (!node) {
        emitComment(gen, "ERROR: NULL node in generateFactor");
        gen->errorCount++;
        return REG_RAX;
    }
    
    Register reg = allocateRegister(gen->regPool);
    if (reg == REG_NONE) {
        reg = REG_RAX;
    }
    
    switch (node->nodeType) {
        case AST_IDENTIFIER:
            {
                char *varScope = (node->scope && strlen(node->scope) > 0) ? node->scope : "global";
                DataType varType = (node->dataType != TYPE_UNKNOWN) ? node->dataType : TYPE_INTEGER;
                loadVariable(gen, reg, node->value, varScope, varType);
            }
            break;
        case AST_MEMBER_ACCESS:
            generateMemberAccess(gen, node);
            // Member access result should be in a register
            // For now, use rax as result register
            reg = REG_RAX;
            break;
        case AST_INTEGER_LITERAL:
            if (node->value) {
                loadConstantInt(gen, reg, atoi(node->value));
            } else {
                emitComment(gen, "ERROR: Integer literal has no value");
                gen->errorCount++;
            }
            break;
        case AST_FLOAT_LITERAL:
            if (node->value) {
                loadConstantFloat(gen, reg, atof(node->value));
            } else {
                emitComment(gen, "ERROR: Float literal has no value");
                gen->errorCount++;
            }
            break;
        case AST_EXPRESSION:
            reg = generateArithExpr(gen, node);
            break;
        default:
            emitComment(gen, "Unsupported factor type");
            break;
    }
    
    return reg;
}

Register generateTerm(CodeGenerator *gen, ASTNode *node) {
    if (!node) {
        emitComment(gen, "ERROR: NULL node in generateTerm");
        gen->errorCount++;
        return REG_RAX;
    }
    
    // For binary operations, we need to handle the tree structure
    if (node->nodeType == AST_BINARY_OP && node->value &&
        (strcmp(node->value, "*") == 0 || strcmp(node->value, "/") == 0)) {
        if (!node->left || !node->right) {
            emitComment(gen, "ERROR: Binary operation missing operands");
            gen->errorCount++;
            return REG_RAX;
        }
        Register left = generateTerm(gen, node->left);
        Register right = generateFactor(gen, node->right);
        
        if (strcmp(node->value, "*") == 0) {
            return generateMulOp(gen, left, right, node->dataType);
        } else {
            return generateDivOp(gen, left, right, node->dataType);
        }
    }
    
    // Not a binary op, handle as factor
    return generateFactor(gen, node);
}

Register generateArithExpr(CodeGenerator *gen, ASTNode *node) {
    if (!node) {
        emitComment(gen, "ERROR: NULL node in generateArithExpr");
        gen->errorCount++;
        return REG_RAX;
    }
    
    // Handle binary operations
    if (node->nodeType == AST_BINARY_OP && node->value &&
        (strcmp(node->value, "+") == 0 || strcmp(node->value, "-") == 0)) {
        if (!node->left || !node->right) {
            emitComment(gen, "ERROR: Binary operation missing operands");
            gen->errorCount++;
            return REG_RAX;
        }
        Register left = generateArithExpr(gen, node->left);
        Register right = generateTerm(gen, node->right);
        
        if (strcmp(node->value, "+") == 0) {
            return generateAddOp(gen, left, right, node->dataType);
        } else {
            return generateSubOp(gen, left, right, node->dataType);
        }
    }
    
    // Handle relational operators
    if (node->nodeType == AST_BINARY_OP && node->value &&
        (strcmp(node->value, "==") == 0 || strcmp(node->value, "<>") == 0 ||
         strcmp(node->value, "<") == 0 || strcmp(node->value, ">") == 0 ||
         strcmp(node->value, "<=") == 0 || strcmp(node->value, ">=") == 0)) {
        return generateRelOp(gen, node, node->value);
    }
    
    // Not a binary op, handle as term
    return generateTerm(gen, node);
}

Register generateExpression(CodeGenerator *gen, ASTNode *node) {
    return generateArithExpr(gen, node);
}

void generateAssignment(CodeGenerator *gen, ASTNode *node) {
    if (!node) {
        emitComment(gen, "ERROR: NULL node in generateAssignment");
        return;
    }
    
    emitComment(gen, "Assignment statement");
    
    if (!node->right) {
        emitComment(gen, "ERROR: Assignment missing right-hand side");
        gen->errorCount++;
        return;
    }
    
    // Generate code for right-hand side
    Register exprReg = generateArithExpr(gen, node->right);
    
    // Store result to left-hand side variable
    if (node->left && node->left->nodeType == AST_IDENTIFIER && node->left->value) {
        // Use "global" scope if scope is NULL or empty
        char *varScope = (node->left->scope && strlen(node->left->scope) > 0) ? node->left->scope : "global";
        DataType varType = (node->right) ? node->right->dataType : TYPE_INTEGER;
        storeVariable(gen, exprReg, node->left->value, varScope, varType);
    } else {
        emitComment(gen, "ERROR: Assignment missing left-hand side identifier");
        gen->errorCount++;
    }
    
    deallocateRegister(gen->regPool, exprReg);
}

void generateIfStatement(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "If statement");
    
    // Generate condition code
    Register condReg = generateExpression(gen, node->left);
    
    // Compare with zero
    emitInstruction(gen, "cmp %s, 0", getRegisterName32(condReg));
    
    char *elseLabel = generateLabel(gen->regPool);
    char *endLabel = generateLabel(gen->regPool);
    
    // Jump to else if condition is false
    emitInstruction(gen, "je %s", elseLabel);
    
    // Generate then block - iterate through siblings, not call generateProgram
    if (node->right) {
        ASTNode *stmt = node->right;
        while (stmt) {
            if (stmt->nodeType != AST_PROGRAM) {
                generateNode(gen, stmt);
            }
            stmt = stmt->next;
        }
    }
    
    emitInstruction(gen, "jmp %s", endLabel);
    
    // Else block
    emitLabel(gen, elseLabel);
    // Note: In the actual grammar, else is optional
    
    emitLabel(gen, endLabel);
    
    deallocateRegister(gen->regPool, condReg);
}

void generateWhileStatement(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "While statement");
    
    char *loopLabel = generateLabel(gen->regPool);
    char *endLabel = generateLabel(gen->regPool);
    
    emitLabel(gen, loopLabel);
    
    // Generate condition code
    Register condReg = generateExpression(gen, node->left);
    
    // Compare with zero
    emitInstruction(gen, "cmp %s, 0", getRegisterName32(condReg));
    emitInstruction(gen, "je %s", endLabel);
    
    // Generate body - iterate through siblings, not call generateProgram
    if (node->right) {
        ASTNode *stmt = node->right;
        while (stmt) {
            if (stmt->nodeType != AST_PROGRAM) {
                generateNode(gen, stmt);
            }
            stmt = stmt->next;
        }
    }
    
    emitInstruction(gen, "jmp %s", loopLabel);
    emitLabel(gen, endLabel);
    
    deallocateRegister(gen->regPool, condReg);
}

void generateReadStatement(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "Read statement");
    
    if (node->left && node->left->nodeType == AST_IDENTIFIER) {
        char *varScope = (node->left->scope && strlen(node->left->scope) > 0) ? node->left->scope : "global";
        SymbolEntry *entry = lookupVariableInScope(gen, node->left->value, varScope);
        if (!entry) {
            gen->errorCount++;
            emitComment(gen, "ERROR: Variable not found for read");
            return;
        }
        
        char *location = getVariableLocation(gen, node->left->value, varScope);
        if (!location) {
            return;
        }
        
        if (entry->type == TYPE_INTEGER) {
            // Setup scanf format string and arguments
            emitInstruction(gen, "mov rdi, format_int");  // Format string
            emitInstruction(gen, "mov rsi, %s", location);  // Address of variable
            emitInstruction(gen, "xor eax, eax");  // No floating point args
            emitInstruction(gen, "call scanf");
        } else if (entry->type == TYPE_FLOAT) {
            emitInstruction(gen, "mov rdi, format_float");
            emitInstruction(gen, "mov rsi, %s", location);
            emitInstruction(gen, "xor eax, eax");
            emitInstruction(gen, "call scanf");
        }
    }
}

void generateWriteStatement(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "Write statement");
    
    if (!node->left) {
        emitComment(gen, "ERROR: Write statement missing expression");
        gen->errorCount++;
        return;
    }
    
    // Generate expression code
    Register exprReg = generateExpression(gen, node->left);
    
    // Get expression type - try to get from node, symbol table, or default to INTEGER
    DataType exprType = TYPE_INTEGER;
    if (node->left->dataType != TYPE_UNKNOWN) {
        exprType = node->left->dataType;
    } else if (node->left->nodeType == AST_IDENTIFIER && node->left->value) {
        // Look up variable type from symbol table
        char *varScope = (node->left->scope && strlen(node->left->scope) > 0) ? node->left->scope : "global";
        SymbolEntry *entry = lookupVariableInScope(gen, node->left->value, varScope);
        if (entry && entry->type != TYPE_UNKNOWN) {
            exprType = entry->type;
        }
    } else if (node->left->nodeType == AST_INTEGER_LITERAL) {
        exprType = TYPE_INTEGER;
    } else if (node->left->nodeType == AST_FLOAT_LITERAL) {
        exprType = TYPE_FLOAT;
    }
    
    // Setup printf format string and arguments
    if (exprType == TYPE_INTEGER) {
        emitInstruction(gen, "mov rdi, format_int_out");  // Format string "%d\n"
        emitInstruction(gen, "mov rsi, %s", getRegisterName32(exprReg));  // Value
        emitInstruction(gen, "xor eax, eax");
        emitInstruction(gen, "call printf");
    } else if (exprType == TYPE_FLOAT) {
        // For floats, we need to load from register to xmm0
        // The register contains the float value (as integer bits), so we need to move it properly
        emitInstruction(gen, "movd xmm0, %s", getRegisterName32(exprReg));
        emitInstruction(gen, "mov rdi, format_float_out");  // Format string "%f\n"
        emitInstruction(gen, "mov eax, 1");  // 1 vector register used
        emitInstruction(gen, "call printf");
    } else {
        emitComment(gen, "ERROR: Unsupported type for write");
        gen->errorCount++;
    }
    
    deallocateRegister(gen->regPool, exprReg);
}

void generateReturnStatement(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "Return statement");
    
    if (node->left) {
        Register exprReg = generateExpression(gen, node->left);
        // Move result to rax (return register)
        emitInstruction(gen, "mov eax, %s", getRegisterName32(exprReg));
        deallocateRegister(gen->regPool, exprReg);
    }
    
    emitEpilogue(gen, gen->regPool->currentFrame);
}

void generateFunctionCall(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "Function call");
    
    // For function calls, we need to:
    // 1. Push arguments (in reverse order for x86-64)
    // 2. Call function
    // 3. Clean up stack
    
    char *funcName = NULL;
    char *className = NULL;
    int isMemberCall = 0;
    
    // Check if this is a member function call (object.method())
    // or regular function call
    if (node->left && node->left->nodeType == AST_IDENTIFIER) {
        funcName = node->left->value;
    } else if (node->left && node->left->nodeType == AST_MEMBER_ACCESS) {
        // Member function call: object.method()
        isMemberCall = 1;
        if (node->left->right && node->left->right->nodeType == AST_IDENTIFIER) {
            funcName = node->left->right->value;
        }
        if (node->left->left && node->left->left->nodeType == AST_IDENTIFIER) {
            // Get class name from object
            SymbolEntry *objEntry = lookupVariableInScope(gen, node->left->left->value, node->scope);
            if (objEntry && objEntry->className) {
                className = objEntry->className;
            }
        }
    }
    
    if (!funcName) {
        gen->errorCount++;
        emitComment(gen, "ERROR: Function name not found");
        return;
    }
    
    // Generate function call
    if (isMemberCall && className) {
        // Member function call: classname_functionname
        char fullName[200];
        sprintf(fullName, "%s_%s", className, funcName);
        emitComment(gen, "Calling member function: %s", fullName);
        emitInstruction(gen, "call %s", fullName);
    } else {
        // Regular function call
        emitComment(gen, "Calling function: %s", funcName);
        emitInstruction(gen, "call %s", funcName);
    }
}

void generateVariableDecl(CodeGenerator *gen, ASTNode *node) {
    if (!node) {
        emitComment(gen, "ERROR: NULL node in generateVariableDecl");
        return;
    }
    
    emitComment(gen, "Variable declaration");
    
    // Variables are allocated on stack at function entry
    // AST structure: node->left = identifier, node->right = initializer expression
    if (node->right) {
        // Has initialization
        Register initReg = generateExpression(gen, node->right);
        if (node->left && node->left->nodeType == AST_IDENTIFIER && node->left->value) {
            // Use "global" scope for variables in main program
            char *varScope = (node->left->scope && strlen(node->left->scope) > 0) ? node->left->scope : "global";
            storeVariable(gen, initReg, node->left->value, varScope, node->dataType);
        } else {
            emitComment(gen, "ERROR: Variable declaration missing identifier");
            gen->errorCount++;
        }
        deallocateRegister(gen->regPool, initReg);
    } else if (node->left && node->left->nodeType == AST_IDENTIFIER && node->left->value) {
        // No initialization, just declare variable (allocate space)
        // Space is already allocated by calculateMemoryOffsets, so just emit a comment
        emitComment(gen, "Variable %s declared (no initialization)", node->left->value);
    } else {
        emitComment(gen, "ERROR: Variable declaration has no identifier or initializer");
        gen->errorCount++;
    }
}

void generateFunctionDef(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "Function definition");
    
    // Extract function name
    char *funcName = "main";  // Default
    char *className = gen->currentClass;  // Get current class if in class context
    int paramCount = 0;
    int isConstructor = 0;
    int isMemberFunction = (className != NULL);
    
    // Find function name and parameters
    ASTNode *child = node->children;
    if (child && child->nodeType == AST_IDENTIFIER) {
        funcName = child->value;
        // Check if constructor (name matches class name or has CONSTRUCT_TOKEN)
        if (className && strcmp(funcName, className) == 0) {
            isConstructor = 1;
        }
        child = child->next;
    }
    
    // Count parameters (if any)
    while (child && child->nodeType == AST_PARAM_DECL) {
        paramCount++;
        child = child->next;
    }
    
    // Create function frame (member function or free function)
    FunctionFrame *frame;
    if (isMemberFunction) {
        frame = createMemberFunctionFrame(gen->regPool, funcName, className, paramCount, isConstructor);
        emitComment(gen, "Member function of class: %s", className);
    } else {
        frame = createFunctionFrame(gen->regPool, funcName, paramCount);
    }
    
    pushFunctionFrame(gen->regPool, frame);
    
    // Calculate memory offsets for variables in this function
    calculateMemoryOffsets(gen, frame);
    
    // Emit function label
    // For member functions, use classname_functionname format
    if (isMemberFunction && className) {
        char fullName[200];
        sprintf(fullName, "%s_%s", className, funcName);
        emitLabel(gen, fullName);
    } else {
        emitLabel(gen, funcName);
    }
    
    // Emit prologue
    emitPrologue(gen, frame);
    
    // For member functions, load 'self' parameter if needed
    if (isMemberFunction && !isConstructor) {
        emitComment(gen, "Load self parameter");
        // Self is at [rbp+16] as first parameter
        emitInstruction(gen, "mov rax, [rbp+16]");  // Load object pointer to rax
        emitComment(gen, "Self (object pointer) now in rax");
    }
    
    // Generate function body
    child = node->children;
    while (child) {
        if (child->nodeType != AST_IDENTIFIER && 
            child->nodeType != AST_PARAM_DECL) {  // Skip function name and params
            generateNode(gen, child);
        }
        child = child->next;
    }
    
    // Emit epilogue
    emitEpilogue(gen, frame);
    
    // Pop function frame
    FunctionFrame *popped = popFunctionFrame(gen->regPool);
    if (popped) {
        free(popped->functionName);
        if (popped->className) free(popped->className);
        free(popped);
    }
    resetStackOffset(gen->regPool);
}

void generateAttributeDecl(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "Attribute declaration");
    
    // Attributes are class data members
    // In a full implementation, they'd be stored in class instance memory
    // For now, treat as regular variables but mark as attributes
    
    if (node->children) {
        // Has initialization
        Register initReg = generateExpression(gen, node->children);
        if (node->value) {
            // Store to attribute location (would need class instance)
            emitComment(gen, "Attribute %s initialized", node->value);
            // In full implementation: storeVariable with class instance offset
        }
        deallocateRegister(gen->regPool, initReg);
    }
}

void generateMemberAccess(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "Member access");
    
    // Member access structure: object.member or self.member
    // node->left: object (or self)
    // node->right: member name
    
    char *objectName = NULL;
    char *memberName = NULL;
    
    // Extract object and member names
    if (node->left && node->left->nodeType == AST_IDENTIFIER) {
        objectName = node->left->value;
    } else if (node->left && node->value && strcmp(node->value, "self") == 0) {
        // Handle self.member
        objectName = "self";
    }
    
    if (node->right && node->right->nodeType == AST_IDENTIFIER) {
        memberName = node->right->value;
    } else if (node->value) {
        // Member name might be in value
        memberName = node->value;
    }
    
    if (!objectName || !memberName) {
        gen->errorCount++;
        emitComment(gen, "ERROR: Invalid member access");
        return;
    }
    
    // Get member location
    char *location = NULL;
    if (strcmp(objectName, "self") == 0) {
        // self.member - use current class context
        if (gen->currentClass) {
            ClassLayout *layout = findClassLayout(gen, gen->currentClass);
            if (layout) {
                // Find member offset
                int memberOffset = -1;
                for (int i = 0; i < layout->attributeCount; i++) {
                    if (layout->attributeNames[i] && strcmp(layout->attributeNames[i], memberName) == 0) {
                        memberOffset = layout->attributeOffsets[i];
                        break;
                    }
                }
                
                if (memberOffset >= 0) {
                    // Load from self (rax) + offset
                    Register reg = allocateRegister(gen->regPool);
                    if (reg == REG_NONE) reg = REG_RAX;
                    
                    emitComment(gen, "self.%s at offset %d", memberName, memberOffset);
                    emitInstruction(gen, "mov %s, [rax+%d]", getRegisterName32(reg), memberOffset);
                    
                    deallocateRegister(gen->regPool, reg);
                    return;
                }
            }
        }
        gen->errorCount++;
        emitComment(gen, "ERROR: Member not found in class");
    } else {
        // object.member - lookup object and add member offset
        location = getMemberLocation(gen, objectName, memberName, node->scope);
        if (location) {
            Register reg = allocateRegister(gen->regPool);
            if (reg == REG_NONE) reg = REG_RAX;
            
            if (node->dataType == TYPE_INTEGER) {
                emitInstruction(gen, "mov %s, %s", getRegisterName32(reg), location);
            } else if (node->dataType == TYPE_FLOAT) {
                emitInstruction(gen, "movss xmm0, %s", location);
                emitInstruction(gen, "movd %s, xmm0", getRegisterName32(reg));
            }
            
            deallocateRegister(gen->regPool, reg);
        }
    }
}

void generateClassDecl(CodeGenerator *gen, ASTNode *node) {
    emitComment(gen, "Class declaration");
    
    // Extract class name
    char *className = NULL;
    ASTNode *child = node->children;
    
    // Find class name (usually first child is identifier)
    if (child && child->nodeType == AST_IDENTIFIER) {
        className = child->value;
    } else if (node->value) {
        className = node->value;
    }
    
    if (!className) {
        className = "UnknownClass";
    }
    
    // Create class layout
    ClassLayout *layout = createClassLayout(gen, className);
    if (!layout) {
        gen->errorCount++;
        return;
    }
    
    // Set current class context
    if (gen->currentClass) free(gen->currentClass);
    gen->currentClass = strdup(className);
    
    emitComment(gen, "Class: %s", className);
    
    // Process class members (attributes and methods)
    child = node->children;
    int attributeOffset = 0;
    
    while (child) {
        if (child->nodeType == AST_ATTRIBUTE_DECL) {
            // Process attribute declaration
            generateAttributeDecl(gen, child);
            
            // Add to class layout
            if (layout->attributeCount < 100 && child->value) {
                int idx = layout->attributeCount;
                layout->attributeNames[idx] = strdup(child->value);
                layout->attributeTypes[idx] = child->dataType;
                layout->attributeOffsets[idx] = attributeOffset;
                
                // Calculate size based on type
                int size = (child->dataType == TYPE_FLOAT) ? 8 : 4;
                attributeOffset += size;
                layout->attributeCount++;
            }
        } else if (child->nodeType == AST_FUNCTION_DECL) {
            // Process member function
            generateNode(gen, child);
        } else if (child->nodeType != AST_IDENTIFIER) {
            // Process other members
            generateNode(gen, child);
        }
        child = child->next;
    }
    
    layout->totalSize = attributeOffset;
    emitComment(gen, "Class %s: %d attributes, total size: %d bytes", className, layout->attributeCount, layout->totalSize);
    
    // Clear current class context
    if (gen->currentClass) {
        free(gen->currentClass);
        gen->currentClass = NULL;
    }
}

void generateProgram(CodeGenerator *gen, ASTNode *node) {
    // First pass: collect float constants by traversing the AST
    // (This is a simplified approach - in production, do a proper two-pass)
    
    // Generate assembly header (float constants will be added later)
    emitDataSection(gen);
    fprintf(gen->outputFile, "\n");
    
    emitBssSection(gen);
    fprintf(gen->outputFile, "\n");
    
    emitTextSection(gen);
    fprintf(gen->outputFile, "\n");
    
    emitGlobalMain(gen);
    fprintf(gen->outputFile, "\n");
    
    // Create a function frame for the main program to handle global variables
    // Use "global" as the frame name to match variable scopes
    FunctionFrame *mainFrame = createFunctionFrame(gen->regPool, "global", 0);
    pushFunctionFrame(gen->regPool, mainFrame);
    
    // Calculate memory offsets for all variables
    calculateMemoryOffsets(gen, mainFrame);
    
    // Emit prologue for main program (set up stack frame)
    emitPrologue(gen, mainFrame);
    
    // Generate code for all statements/declarations
    // In the parser, statements are linked via 'next' (siblings), not 'children'
    // The first statement is the program node itself (if it's not AST_PROGRAM)
    // or we need to iterate through siblings
    ASTNode *stmt = node->next;  // First statement is a sibling
    if (!stmt && node->nodeType != AST_PROGRAM) {
        // If this node is not AST_PROGRAM, it might be the first statement
        stmt = node;
    }
    while (stmt) {
        if (stmt->nodeType != AST_PROGRAM) {
            generateNode(gen, stmt);
        }
        stmt = stmt->next;
    }
    
    // Exit program (before epilogue)
    emitInstruction(gen, "mov eax, 60");  // sys_exit
    emitInstruction(gen, "xor edi, edi");  // exit code 0
    emitInstruction(gen, "syscall");
    
    // Emit epilogue for main program (though we never return due to syscall)
    emitEpilogue(gen, mainFrame);
    
    // Pop the frame
    popFunctionFrame(gen->regPool);
    
    // Emit float constants in data section (rewind and add them)
    // For now, we'll write them at the end of the file
    // In a production compiler, we'd do a two-pass approach
    if (gen->floatConstants) {
        // Note: This is a simplified approach. In production, rewrite the data section
        fprintf(gen->outputFile, "\n    ; Float constants (should be in .data section)\n");
        FloatConstant *fc = gen->floatConstants;
        while (fc) {
            fprintf(gen->outputFile, "    float_const_%d dd %.10f\n", fc->id, fc->value);
            fc = fc->next;
        }
    }
}

void generateNode(CodeGenerator *gen, ASTNode *node) {
    if (!node) return;
    
    switch (node->nodeType) {
        case AST_PROGRAM:
            generateProgram(gen, node);
            break;
        case AST_CLASS_DECL:
            generateClassDecl(gen, node);
            break;
        case AST_FUNCTION_DECL:
            generateFunctionDef(gen, node);
            break;
        case AST_VAR_DECL:
            generateVariableDecl(gen, node);
            break;
        case AST_ASSIGNMENT:
            generateAssignment(gen, node);
            break;
        case AST_EXPRESSION:
            generateExpression(gen, node);
            break;
        case AST_IF_STATEMENT:
            generateIfStatement(gen, node);
            break;
        case AST_WHILE_STATEMENT:
            generateWhileStatement(gen, node);
            break;
        case AST_READ_STATEMENT:
            generateReadStatement(gen, node);
            break;
        case AST_WRITE_STATEMENT:
            generateWriteStatement(gen, node);
            break;
        case AST_RETURN_STATEMENT:
            generateReturnStatement(gen, node);
            break;
        case AST_FUNCTION_CALL:
            generateFunctionCall(gen, node);
            break;
        case AST_MEMBER_ACCESS:
            generateMemberAccess(gen, node);
            break;
        case AST_ATTRIBUTE_DECL:
            generateAttributeDecl(gen, node);
            break;
        default:
            // Generate code for children
            ASTNode *child = node->children;
            while (child) {
                generateNode(gen, child);
                child = child->next;
            }
            break;
    }
}

// ============================================================================
// Main Code Generation Entry Point
// ============================================================================

// Generate error file
void generateCodegenErrorFile(CodeGenerator *gen, const char *filename) {
    FILE *errorFile = fopen(filename, "w");
    if (!errorFile) {
        fprintf(stderr, "Cannot open error file %s for writing\n", filename);
        return;
    }
    
    fprintf(errorFile, "=== Code Generation Errors ===\n");
    fprintf(errorFile, "Total errors: %d\n\n", gen->errorCount);
    
    if (gen->errorCount == 0) {
        fprintf(errorFile, "No code generation errors found.\n");
    } else {
        fprintf(errorFile, "Errors occurred during code generation.\n");
        fprintf(errorFile, "Check the generated assembly file for error comments.\n");
    }
    
    fclose(errorFile);
    printf("Error file written to %s\n", filename);
}

void generateCode(CodeGenerator *gen) {
    if (!gen || !gen->ast) {
        fprintf(stderr, "Invalid code generator or AST\n");
        return;
    }
    
    printf("Starting code generation...\n");
    printf("Target architecture: x86-64\n");
    printf("Register allocation: Simple pool with spill-to-stack\n");
    printf("Memory management: Stack-based allocation\n");
    printf("Output file: %s\n", gen->outputFilename);
    
    // Traverse AST and generate code
    generateNode(gen, gen->ast);
    
    // Generate error file
    char errorFilename[256];
    strncpy(errorFilename, gen->outputFilename, 250);
    char *ext = strrchr(errorFilename, '.');
    if (ext) {
        strcpy(ext, "_errors.txt");
    } else {
        strcat(errorFilename, "_errors.txt");
    }
    generateCodegenErrorFile(gen, errorFilename);
    
    printf("Code generation completed.\n");
    printf("Generated %s assembly file.\n", gen->outputFilename);
    if (gen->errorCount > 0) {
        printf("Warning: %d errors encountered during code generation.\n", gen->errorCount);
    }
}

