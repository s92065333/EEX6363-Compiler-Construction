#!/bin/bash

# Test script for Semantic Analyzer
echo "=== Testing Semantic Analyzer for TMA 3 ==="
echo "Compiler Construction - EEX6363"
echo "The Open University of Sri Lanka"
echo ""

# Build the semantic analyzer
echo "Building semantic analyzer..."
./build.sh

if [ $? -ne 0 ]; then
    echo "Build failed!"
    exit 1
fi

echo ""
echo "=== Running Test Cases ==="
echo ""

# Test case 1: Valid program
echo "Test 1: Valid program with proper declarations"
echo "----------------------------------------"
./semantic_analyzer ../source-files/test_valid_program.src
echo ""

# Test case 2: Undeclared variable
echo "Test 2: Undeclared variable usage"
echo "----------------------------------------"
./semantic_analyzer ../source-files/test_undeclared_variable.src
echo ""

# Test case 3: Type mismatch
echo "Test 3: Type mismatch errors"
echo "----------------------------------------"
./semantic_analyzer ../source-files/test_type_mismatch.src
echo ""

# Test case 4: Duplicate declaration
echo "Test 4: Duplicate declaration"
echo "----------------------------------------"
./semantic_analyzer ../source-files/test_duplicate_declaration.src
echo ""

# Test case 5: Complex expressions
echo "Test 5: Complex expressions"
echo "----------------------------------------"
./semantic_analyzer ../source-files/test_complex_expressions.src
echo ""

# Test case 6: Control structures
echo "Test 6: Control structures"
echo "----------------------------------------"
./semantic_analyzer ../source-files/test_control_structures.src
echo ""

echo "=== Test Summary ==="
echo "All test cases completed."
echo "Check the generated symbol_table.txt and semantic_errors.txt files for results."
echo ""
echo "Files generated:"
echo "- symbol_table.txt: Symbol table output"
echo "- semantic_errors.txt: Semantic error report"
