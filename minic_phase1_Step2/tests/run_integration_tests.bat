@echo off
setlocal
cd /d "%~dp0\.."
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp lexer\tokens.cpp lexer\lexer.cpp parser\parser.cpp semantic\symbol_table.cpp semantic\type_checker.cpp errors\compile_error.cpp errors\error_reporter.cpp ast\ast_printer.cpp -o minic.exe
if errorlevel 1 exit /b 1
g++ -std=c++17 -Wall -Wextra -pedantic tests\run_integration_tests.cpp -o tests\run_integration_tests.exe
if errorlevel 1 exit /b 1
tests\run_integration_tests.exe minic.exe
exit /b %errorlevel%
