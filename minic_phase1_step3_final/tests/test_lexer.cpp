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

    // اعشاری: فقط برای اینکه a[1.5] خطای «معنایی» باشد، نه واژگانی
    {
        ErrorReporter e2;
        Lexer lx("1.5 12", e2);
        auto t = lx.tokenize();
        assert(t[0].type == TokenType::FLOAT_LIT && t[0].value == "1.5");
        assert(t[1].type == TokenType::INT_LIT);
        assert(!e2.hasErrors());
    }
    {   // 1.5abc و 1. هنوز خطای واژگانی‌اند
        ErrorReporter e3;
        Lexer lx("1.5abc", e3);
        lx.tokenize();
        assert(e3.hasErrors());
    }
    return 0;
}
