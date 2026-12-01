#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "ast/ast_printer.hpp"
#include "errors/error_reporter.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "semantic/type_checker.hpp"

namespace {
void printUsage(std::ostream& out, const char* executable) {
    out << "MiniC Front End (C++17)\n"
        << "Usage: " << executable << " <source-file> [options]\n\n"
        << "Options:\n"
        << "  --tokens   Print the token stream produced by Lexer\n"
        << "  --ast      Print the AST (with semantic annotations when available)\n"
        << "  --help     Show this help message\n";
}
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(std::cerr, argv[0]);
        return 2;
    }

    std::string sourcePath;
    bool showTokens = false;
    bool showAst = false;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--help" || argument == "-h") {
            printUsage(std::cout, argv[0]);
            return 0;
        } else if (argument == "--tokens") {
            showTokens = true;
        } else if (argument == "--ast") {
            showAst = true;
        } else if (!argument.empty() && argument[0] == '-') {
            std::cerr << "Unknown option: " << argument << '\n';
            printUsage(std::cerr, argv[0]);
            return 2;
        } else if (sourcePath.empty()) {
            sourcePath = argument;
        } else {
            std::cerr << "Only one source file can be compiled at a time.\n";
            return 2;
        }
    }

    if (sourcePath.empty()) {
        std::cerr << "No source file was specified.\n";
        return 2;
    }

    std::ifstream input(sourcePath);
    if (!input) {
        std::cerr << "Cannot open source file: " << sourcePath << '\n';
        return 2;
    }

    std::ostringstream sourceBuffer;
    sourceBuffer << input.rdbuf();
    const std::string source = sourceBuffer.str();

    ErrorReporter errors;

    // Stage 1: source code -> tokens.
    Lexer lexer(source, errors);
    const std::vector<Token> tokens = lexer.tokenize();

    if (showTokens) {
        std::cout << "=== TOKENS ===\n";
        for (const Token& token : tokens) std::cout << token << '\n';
    }

    // Stage 2: tokens -> AST. Do not parse a damaged token stream:
    // this prevents lexical errors from generating misleading syntax cascades.
    std::unique_ptr<ast::Program> program;
    if (errors.count(ErrorKind::Lexical) == 0) {
        Parser parser(tokens, errors);
        program = parser.parse();
    }

    // Stage 3: AST -> annotated AST.
    // TypeChecker owns the stable SymbolTable archive referenced by SymbolIds.
    // Keep it alive until after the AST has been printed/consumed.
    std::unique_ptr<TypeChecker> checker;
    const bool hasFrontEndErrors =
        errors.count(ErrorKind::Lexical) > 0 ||
        errors.count(ErrorKind::Syntax) > 0;

    if (!hasFrontEndErrors && program) {
        checker = std::make_unique<TypeChecker>(errors);
        checker->check(*program);
    }

    if (showAst && program) {
        std::cout << "=== AST";
        if (checker && errors.count(ErrorKind::Semantic) == 0)
            std::cout << " (annotated)";
        else
            std::cout << " (partial / without complete semantic annotations)";
        std::cout << " ===\n";
        ast::print(std::cout, *program, true);
    }

    if (errors.hasErrors()) {
        errors.print(std::cerr);
        return 1;
    }

    std::cout << "MiniC: compilation successful.\n";
    return 0;
}
