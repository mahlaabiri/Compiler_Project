@echo off
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp lexer\tokens.cpp lexer\lexer.cpp parser\parser.cpp semantic\symbol_table.cpp semantic\type_checker.cpp errors\compile_error.cpp errors\error_reporter.cpp ast\ast_printer.cpp -o minic.exe
if errorlevel 1 exit /b 1
echo Build successful.
