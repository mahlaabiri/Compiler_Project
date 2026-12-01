@echo off
setlocal
cd /d "%~dp0\.."
g++ -std=c++17 tests\run_unit_tests.cpp -o tests\run_unit_tests.exe
if errorlevel 1 exit /b 1
tests\run_unit_tests.exe
exit /b %errorlevel%
