#ifndef TOKENS_HPP
#define TOKENS_HPP

#include <iostream>
#include <string>

enum class TokenType {
    // Keywords
    KW_INT,
    KW_BOOL,
    KW_VOID,
    KW_FINAL,
    KW_IF,
    KW_ELSE,
    KW_WHILE,
    KW_FOR,
    KW_RETURN,
    KW_PRINT,
    KW_TRUE,
    KW_FALSE,
    KW_AND,
    KW_OR,
    KW_NOT,
    KW_BREAK,
    KW_CONTINUE,

    // Identifiers and Literals
    IDENT,
    INT_LIT,

    // Operators
    PLUS,       // +
    MINUS,      // -
    MUL,        // *
    DIV,        // /
    MOD,        // %
    ASSIGN,     // =
    EQ,         // ==
    NEQ,        // !=
    LT,         // <
    GT,         // >
    LTE,        // <=
    GTE,        // >=
    INCREMENT,  // ++
    DECREMENT,  // --

    // Delimiters
    LPAREN,     // (
    RPAREN,     // )
    LBRACK,     // [
    RBRACK,     // ]
    LBRACE,     // {
    RBRACE,     // }
    SEMICOLON,  // ;
    COMMA,      // ,

    // Error and End of File
    INVALID,    // اضافه شده برای کاراکتر نامعتبر واژگانی
    EOF_TOKEN
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;

    Token(
        TokenType type,
        const std::string& value,
        int line,
        int column
    );
};

std::string tokenTypeName(TokenType type);
std::ostream& operator<<(std::ostream& out, const Token& token);

#endif