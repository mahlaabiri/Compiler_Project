cmake_minimum_required(VERSION 3.16)
project(MiniCFrontEnd LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(minic
    main.cpp lexer/tokens.cpp lexer/lexer.cpp parser/parser.cpp
    semantic/symbol_table.cpp semantic/type_checker.cpp
    errors/compile_error.cpp errors/error_reporter.cpp
    ast/ast_printer.cpp)
target_include_directories(minic PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
