#!/bin/bash

# Test script for the complete compiler
# Tests all phases: Lexical Analysis, Syntax Analysis, Semantic Analysis, Code Generation

echo "=========================================="
echo "Compiler Test Suite"
echo "=========================================="
echo ""

COMPILER="./compiler"
TEST_DIR="../source-files"
OUTPUT_DIR="./test_outputs"

# Create output directory
mkdir -p $OUTPUT_DIR

# Test counter
PASSED=0
FAILED=0

# Function to run a test
run_test() {
    local test_file=$1
    local test_name=$(basename "$test_file" .src)
    
    echo "----------------------------------------"
    echo "Test: $test_name"
    echo "File: $test_file"
    echo "----------------------------------------"
    
    local output_file="$OUTPUT_DIR/${test_name}.s"
    local error_file="$OUTPUT_DIR/${test_name}_errors.txt"
    
    # Run compiler
    if $COMPILER "$test_file" "$output_file" > "$OUTPUT_DIR/${test_name}.log" 2>&1; then
        echo "✓ Compilation completed"
        
        # Check if output file was created
        if [ -f "$output_file" ]; then
            echo "✓ Assembly file generated: $output_file"
            PASSED=$((PASSED + 1))
        else
            echo "✗ Assembly file not generated"
            FAILED=$((FAILED + 1))
        fi
        
        # Check if symbol table was created
        if [ -f "symbol_table.txt" ]; then
            echo "✓ Symbol table generated"
        fi
        
        # Check if semantic errors file was created
        if [ -f "semantic_errors.txt" ]; then
            echo "✓ Semantic errors file generated"
        fi
        
    else
        echo "✗ Compilation failed"
        FAILED=$((FAILED + 1))
    fi
    
    echo ""
}

# Check if compiler exists
if [ ! -f "$COMPILER" ]; then
    echo "Error: Compiler not found. Please build it first:"
    echo "  make"
    exit 1
fi

# Run tests
echo "Running test suite..."
echo ""

# Test 1: Valid program
if [ -f "$TEST_DIR/test_valid_program.src" ]; then
    run_test "$TEST_DIR/test_valid_program.src"
fi

# Test 2: Arithmetic operations
if [ -f "$TEST_DIR/test_complex_expressions.src" ]; then
    run_test "$TEST_DIR/test_complex_expressions.src"
fi

# Test 3: Control structures
if [ -f "$TEST_DIR/test_control_structures.src" ]; then
    run_test "$TEST_DIR/test_control_structures.src"
fi

# Test 4: Functions
if [ -f "$TEST_DIR/test_functions.src" ]; then
    run_test "$TEST_DIR/test_functions.src"
fi

# Test 5: Loops
if [ -f "$TEST_DIR/test_loop.src" ]; then
    run_test "$TEST_DIR/test_loop.src"
fi

# Test 6: Arrays
if [ -f "$TEST_DIR/test_arrays.src" ]; then
    run_test "$TEST_DIR/test_arrays.src"
fi

# Test 7: Classes
if [ -f "$TEST_DIR/test_classes.src" ]; then
    run_test "$TEST_DIR/test_classes.src"
fi

# Test all remaining .src files
for test_file in "$TEST_DIR"/*.src; do
    if [ -f "$test_file" ]; then
        test_name=$(basename "$test_file" .src)
        # Skip if already tested
        case "$test_name" in
            test_valid_program|test_complex_expressions|test_control_structures|test_functions|test_loop|test_arrays|test_classes)
                continue
                ;;
            *)
                run_test "$test_file"
                ;;
        esac
    fi
done

# Summary
echo "=========================================="
echo "Test Summary"
echo "=========================================="
echo "Passed: $PASSED"
echo "Failed: $FAILED"
echo "Total:  $((PASSED + FAILED))"
echo ""

if [ $FAILED -eq 0 ]; then
    echo "✓ All tests passed!"
    exit 0
else
    echo "✗ Some tests failed"
    exit 1
fi

