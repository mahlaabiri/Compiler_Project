#include <cassert>
#include <string>
#include <vector>
#include "../lexer/lexer.hpp"

int main() {
    const std::string source = "int x = 12; // comment\n/* block */ bool ok = true && !false;";
    ErrorReporter errors;
    Lexer lexer(source, errors);
    auto tokens = lexer.tokenize();
    const std::vector<TokenType> expected = {
        TokenType::KW_INT, TokenType::IDENT, TokenType::ASSIGN, TokenType::INT_LIT,
        TokenType::SEMICOLON, TokenType::KW_BOOL, TokenType::IDENT, TokenType::ASSIGN,
        TokenType::KW_TRUE, TokenType::KW_AND, TokenType::KW_NOT, TokenType::KW_FALSE,
        TokenType::SEMICOLON, TokenType::EOF_TOKEN
    };
    assert(tokens.size() == expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) assert(tokens[i].type == expected[i]);
    assert(tokens[0].line == 1 && tokens[0].column == 1);
    assert(tokens[3].value == "12");
    assert(tokens[9].value == "&&"); // alias keeps original lexeme
    assert(!errors.hasErrors());
    return 0;
}
