@echo off
REM Enable error exit on failure
setlocal enabledelayedexpansion

echo Running Flex...
flex lexer.l
if errorlevel 1 (
    echo Flex failed.
    exit /b 1
)
echo Flex done.

echo Running Bison...
bison -d parser.y
if errorlevel 1 (
    echo Bison failed.
    exit /b 1
)
echo Bison done.

echo Compiling with GCC...
gcc lex.yy.c parser.tab.c symtab.c ast.c semantic_analyzer.c -o semantic_analyzer.exe
if errorlevel 1 (
    echo GCC compilation failed.
    exit /b 1
)
echo GCC compile done.

echo Build successful! Executable: semantic_analyzer.exe

@REM .\semantic_analyzer.exe .\test_input_2c.txt