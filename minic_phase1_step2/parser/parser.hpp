#ifndef MINIC_PARSER_HPP
#define MINIC_PARSER_HPP
#include <memory>
#include <vector>
#include <unordered_set>
#include "../lexer/tokens.hpp"
#include "../ast/nodes.hpp"
#include "../errors/error_reporter.hpp"

class Parser {
public:
    Parser(const std::vector<Token>& tokens, ErrorReporter& errors);
    std::unique_ptr<ast::Program> parse();
private:
    std::vector<Token> tokens_; ErrorReporter& errors_; std::size_t current_ = 0;
    std::unordered_set<const ast::Expr*> groupedExpressions_;
    const Token& peek(std::size_t n=0) const; const Token& previous() const;
    bool check(TokenType t) const; bool match(TokenType t); bool atEnd() const;
    bool isTypeToken(TokenType t) const;
    Token advance(); Token consume(TokenType t, const std::string& message);
    void syntax(const Token& t, const std::string& message); void synchronize();
    Type parseType(); Type parseReturnType();
    ast::DeclPtr parseTopDecl(); ast::DeclPtr parseFunction(Type rt, Token name);
    ast::DeclPtr parseVarOrArray(Type type, Token name, bool consumeSemi=true);
    ast::DeclPtr parseConstDecl();
    std::unique_ptr<ast::Param> parseParam();
    std::unique_ptr<ast::Block> parseBlock(); ast::StmtPtr parseStatement(); ast::StmtPtr parseEmbedded();
    ast::StmtPtr parseForInit(); ast::StmtPtr parseForPost();
    ast::ExprPtr parseExpression(); ast::ExprPtr parseOr(); ast::ExprPtr parseAnd(); ast::ExprPtr parseEquality();
    ast::ExprPtr parseRelational(); ast::ExprPtr parseAdd(); ast::ExprPtr parseMultiply(); ast::ExprPtr parseUnary();
    ast::ExprPtr parsePostfix(); ast::ExprPtr parsePrimary(); ast::ExprPtr parseArrayInit();
    bool startsExpression(TokenType t) const;
};
#endif
