#include "lexer.hpp"
#include <cctype>
#include <unordered_map>

Lexer::Lexer(const std::string& s, ErrorReporter& e) : source_(s), errors_(e) {}
char Lexer::peek(std::size_t o) const { return pos_ + o < source_.size() ? source_[pos_ + o] : '\0'; }
char Lexer::advance() { char c = peek(); if (c) { ++pos_; if (c == '\n') { ++line_; column_ = 1; } else ++column_; } return c; }
bool Lexer::match(char c) { if (peek() != c) return false; advance(); return true; }
Token Lexer::make(TokenType t, std::size_t start, int ln, int col) const { return Token(t, source_.substr(start, pos_ - start), ln, col); }
void Lexer::skipWhitespaceAndComments() {
    for (;;) {
        while (peek() == ' ' || peek() == '\t' || peek() == '\r' || peek() == '\n') advance();
        if (peek() == '/' && peek(1) == '/') { while (peek() && peek() != '\n') advance(); continue; }
        if (peek() == '/' && peek(1) == '*') {
            int ln = line_, col = column_; advance(); advance();
            bool closed = false;
            while (peek()) { if (peek() == '*' && peek(1) == '/') { advance(); advance(); closed = true; break; } advance(); }
            if (!closed) errors_.report(ErrorKind::Lexical, "unterminated block comment", ln, col);
            continue;
        }
        break;
    }
}
Token Lexer::scanToken() {
    skipWhitespaceAndComments();
    std::size_t start = pos_; int ln = line_, col = column_;
    char c = advance();
    if (!c) return Token(TokenType::EOF_TOKEN, "", ln, col);
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') advance();
        std::string word = source_.substr(start, pos_ - start);
        static const std::unordered_map<std::string, TokenType> kw = {
            {"int",TokenType::KW_INT},{"bool",TokenType::KW_BOOL},{"void",TokenType::KW_VOID},
            {"final",TokenType::KW_FINAL},{"if",TokenType::KW_IF},{"else",TokenType::KW_ELSE},
            {"while",TokenType::KW_WHILE},{"for",TokenType::KW_FOR},{"return",TokenType::KW_RETURN},
            {"print",TokenType::KW_PRINT},{"true",TokenType::KW_TRUE},{"false",TokenType::KW_FALSE},
            {"and",TokenType::KW_AND},{"or",TokenType::KW_OR},{"not",TokenType::KW_NOT},
            {"break",TokenType::KW_BREAK},{"continue",TokenType::KW_CONTINUE}
        };
        auto it = kw.find(word); return make(it == kw.end() ? TokenType::IDENT : it->second, start, ln, col);
    }
    if (std::isdigit(static_cast<unsigned char>(c))) {
        while (std::isdigit(static_cast<unsigned char>(peek()))) advance();
        if (std::isalpha(static_cast<unsigned char>(peek())) || peek() == '_') {
            while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') advance();
            Token t = make(TokenType::INVALID, start, ln, col);
            errors_.report(ErrorKind::Lexical, "invalid token '" + t.value + "' (integer literal cannot be followed by letters)", ln, col);
            return t;
        }
        if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peek(1)))) {
            advance();
            while (std::isdigit(static_cast<unsigned char>(peek()))) advance();
            if (std::isalpha(static_cast<unsigned char>(peek())) || peek() == '_') {
                while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') advance();
                Token t = make(TokenType::INVALID, start, ln, col);
                errors_.report(ErrorKind::Lexical, "invalid token '" + t.value + "' (number cannot be followed by letters)", ln, col);
                return t;
            }
            return make(TokenType::FLOAT_LIT, start, ln, col);
        }
        return make(TokenType::INT_LIT, start, ln, col);
    }
    auto one = [&](TokenType t){ return make(t,start,ln,col); };
    switch (c) {
        case '+': return one(match('+') ? TokenType::INCREMENT : TokenType::PLUS);
        case '-': return one(match('-') ? TokenType::DECREMENT : TokenType::MINUS);
        case '*': return one(TokenType::MUL);
        case '/': return one(TokenType::DIV);
        case '%': return one(TokenType::MOD);
        case '(': return one(TokenType::LPAREN); case ')': return one(TokenType::RPAREN);
        case '[': return one(TokenType::LBRACK); case ']': return one(TokenType::RBRACK);
        case '{': return one(TokenType::LBRACE); case '}': return one(TokenType::RBRACE);
        case ';': return one(TokenType::SEMICOLON); case ',': return one(TokenType::COMMA);
        case '=': return one(match('=') ? TokenType::EQ : TokenType::ASSIGN);
        case '!': return one(match('=') ? TokenType::NEQ : TokenType::KW_NOT);
        case '<': return one(match('=') ? TokenType::LTE : TokenType::LT);
        case '>': return one(match('=') ? TokenType::GTE : TokenType::GT);
        case '&': if (match('&')) return one(TokenType::KW_AND); break;
        case '|': if (match('|')) return one(TokenType::KW_OR); break;
    }
    Token t = make(TokenType::INVALID,start,ln,col);
    errors_.report(ErrorKind::Lexical, "invalid character '" + t.value + "'", ln, col);
    return t;
}
std::vector<Token> Lexer::tokenize() {
    std::vector<Token> out;
    for (;;) { Token t = scanToken(); out.push_back(t); if (t.type == TokenType::EOF_TOKEN) break; }
    return out;
}
