#ifndef MINIC_LEXER_HPP
#define MINIC_LEXER_HPP
#include <string>
#include <vector>
#include "tokens.hpp"
#include "../errors/error_reporter.hpp"

class Lexer {
public:
    Lexer(const std::string& source, ErrorReporter& errors);
    std::vector<Token> tokenize();
private:
    const std::string& source_;
    ErrorReporter& errors_;
    std::size_t pos_ = 0;
    int line_ = 1, column_ = 1;
    char peek(std::size_t offset = 0) const;
    char advance();
    bool match(char expected);
    void skipWhitespaceAndComments();
    Token make(TokenType type, std::size_t start, int line, int col) const;
    Token scanToken();
};
#endif
