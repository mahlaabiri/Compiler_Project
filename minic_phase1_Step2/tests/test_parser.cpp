#include <cassert>
#include <vector>
#include "../parser/parser.hpp"

int main() {
    std::vector<Token> tokens = {
        {TokenType::KW_INT,"int",1,1}, {TokenType::IDENT,"main",1,5},
        {TokenType::LPAREN,"(",1,9}, {TokenType::RPAREN,")",1,10},
        {TokenType::LBRACE,"{",1,12}, {TokenType::KW_RETURN,"return",1,14},
        {TokenType::INT_LIT,"0",1,21}, {TokenType::SEMICOLON,";",1,22},
        {TokenType::RBRACE,"}",1,24}, {TokenType::EOF_TOKEN,"",1,25}
    };
    ErrorReporter errors;
    Parser parser(tokens, errors);
    auto program = parser.parse();
    assert(!errors.hasErrors());
    assert(program && program->declarations.size() == 1);
    auto* function = ast::as<ast::FunctionDecl>(program->declarations[0].get());
    assert(function && function->name == "main");
    assert(function->body && function->body->items.size() == 1);
    assert(ast::isa<ast::ReturnStmt>(function->body->items[0].get()));
    return 0;
}
