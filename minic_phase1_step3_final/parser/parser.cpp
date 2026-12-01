#include "parser.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>

Parser::Parser(const std::vector<Token>& t, ErrorReporter& e) : errors_(e) { for (const auto& token : t) if (token.type != TokenType::INVALID) tokens_.push_back(token); if (tokens_.empty() || tokens_.back().type != TokenType::EOF_TOKEN) tokens_.emplace_back(TokenType::EOF_TOKEN, "", 1, 1); }
const Token& Parser::peek(std::size_t n) const { return tokens_[std::min(current_+n,tokens_.size()-1)]; }
const Token& Parser::previous() const { return tokens_[current_ ? current_-1 : 0]; }
bool Parser::atEnd() const { return peek().type == TokenType::EOF_TOKEN; }
bool Parser::check(TokenType t) const { return peek().type == t; }
bool Parser::match(TokenType t) { if (!check(t)) return false; advance(); return true; }
Token Parser::advance() { if (!atEnd()) ++current_; return previous(); }
bool Parser::isTypeToken(TokenType t) const { return t==TokenType::KW_INT || t==TokenType::KW_BOOL; }
Token Parser::consume(TokenType t,const std::string& m) { if(check(t)) return advance(); syntax(peek(),m); return Token(t,"",peek().line,peek().column); }
void Parser::syntax(const Token& t,const std::string& m) { errors_.report(ErrorKind::Syntax,m,t.line,t.column); }
void Parser::synchronize() { if (previous().type==TokenType::SEMICOLON) return; if (!atEnd()) advance(); while(!atEnd()) { if(previous().type==TokenType::SEMICOLON) return; switch(peek().type) { case TokenType::KW_INT: case TokenType::KW_BOOL: case TokenType::KW_FINAL: case TokenType::KW_IF: case TokenType::KW_WHILE: case TokenType::KW_FOR: case TokenType::KW_RETURN: case TokenType::KW_PRINT: case TokenType::RBRACE: return; default: advance(); } } }
Type Parser::parseType() { if(match(TokenType::KW_INT)) return Type::INT; if(match(TokenType::KW_BOOL)) return Type::BOOL; syntax(peek(),"expected type 'int' or 'bool'"); if(!atEnd()) advance(); return Type::ERROR_; }
Type Parser::parseReturnType() { if(match(TokenType::KW_VOID)) return Type::VOID_; return parseType(); }
std::unique_ptr<ast::Program> Parser::parse() {
    std::vector<ast::DeclPtr> ds; int ln=peek().line, col=peek().column;
    while(!atEnd()) { std::size_t before=current_; std::size_t errorCount=errors_.count(ErrorKind::Syntax); try { auto d=parseTopDecl(); if(d) ds.push_back(std::move(d)); } catch(...) { synchronize(); } if(errors_.count(ErrorKind::Syntax)>errorCount) synchronize(); if(current_==before && !atEnd()) advance(); }
    return std::make_unique<ast::Program>(std::move(ds),ln,col);
}
ast::DeclPtr Parser::parseTopDecl() {
    if(check(TokenType::KW_FINAL)) return parseConstDecl();
    Type rt=parseReturnType(); Token name=consume(TokenType::IDENT,"expected identifier after type");
    if(check(TokenType::LPAREN)) return parseFunction(rt,name);
    if(rt==Type::VOID_) syntax(name,"void is allowed only as a function return type");
    return parseVarOrArray(rt,name,true);
}
ast::DeclPtr Parser::parseFunction(Type rt,Token name) {
    consume(TokenType::LPAREN,"expected '('"); std::vector<std::unique_ptr<ast::Param>> ps;
    if(!check(TokenType::RPAREN)) { do { ps.push_back(parseParam()); } while(match(TokenType::COMMA)); }
    consume(TokenType::RPAREN,"expected ')' after parameters"); auto body=parseBlock();
    return std::make_unique<ast::FunctionDecl>(rt,name.value,std::move(ps),std::move(body),name.line,name.column);
}
std::unique_ptr<ast::Param> Parser::parseParam() { Type t=parseType(); Token n=consume(TokenType::IDENT,"expected parameter name"); return std::make_unique<ast::Param>(t,n.value,n.line,n.column); }
ast::DeclPtr Parser::parseVarOrArray(Type t,Token n,bool semi) {
    std::optional<long long> len; ast::ExprPtr init;
    if(match(TokenType::LBRACK)) {
        const bool negative = match(TokenType::MINUS);
        Token num=consume(TokenType::INT_LIT,"expected integer array length");
        try {
            long long parsed=std::stoll(num.value);
            len=negative ? -parsed : parsed;
        } catch(...) {
            syntax(num,"integer array length is outside the supported range");
            len=0;
        }
        consume(TokenType::RBRACK,"expected ']' after array length");
        if(match(TokenType::ASSIGN)) init=parseArrayInit();
    }
    else if(match(TokenType::ASSIGN)) init=parseExpression();
    if(semi) consume(TokenType::SEMICOLON,"expected ';' after declaration");
    return std::make_unique<ast::VarDecl>(t,n.value,len,std::move(init),n.line,n.column);
}
ast::DeclPtr Parser::parseConstDecl() { Token start=consume(TokenType::KW_FINAL,"expected final"); Type t=parseType(); Token n=consume(TokenType::IDENT,"expected constant name"); consume(TokenType::ASSIGN,"constant requires an initializer"); auto e=parseExpression(); consume(TokenType::SEMICOLON,"expected ';' after constant declaration"); return std::make_unique<ast::ConstDecl>(t,n.value,std::move(e),start.line,start.column); }
std::unique_ptr<ast::Block> Parser::parseBlock() { Token b=consume(TokenType::LBRACE,"expected '{'"); std::vector<ast::StmtPtr> items; while(!check(TokenType::RBRACE)&&!atEnd()) { std::size_t old=current_; std::size_t errorCount=errors_.count(ErrorKind::Syntax); try { auto s=parseStatement(); if(s) items.push_back(std::move(s)); } catch(...) { synchronize(); } if(errors_.count(ErrorKind::Syntax)>errorCount) synchronize(); if(old==current_&&!atEnd()) advance(); } consume(TokenType::RBRACE,"expected '}' after block"); return std::make_unique<ast::Block>(std::move(items),b.line,b.column); }
ast::StmtPtr Parser::parseStatement() {
    if(check(TokenType::KW_FINAL)) return std::unique_ptr<ast::Stmt>(parseConstDecl().release());
    if(isTypeToken(peek().type)) { Type t=parseType(); Token n=consume(TokenType::IDENT,"expected variable name"); return std::unique_ptr<ast::Stmt>(parseVarOrArray(t,n,true).release()); }
    return parseEmbedded();
}
ast::StmtPtr Parser::parseEmbedded() {
    if(check(TokenType::LBRACE)) return parseBlock();
    if(match(TokenType::KW_IF)) { Token k=previous(); consume(TokenType::LPAREN,"expected '(' after if"); auto c=parseExpression(); consume(TokenType::RPAREN,"expected ')' after condition"); auto a=parseStatement(); ast::StmtPtr b; if(match(TokenType::KW_ELSE)) b=parseStatement(); return std::make_unique<ast::IfStmt>(std::move(c),std::move(a),std::move(b),k.line,k.column); }
    if(match(TokenType::KW_WHILE)) { Token k=previous(); consume(TokenType::LPAREN,"expected '(' after while"); auto c=parseExpression(); consume(TokenType::RPAREN,"expected ')' after condition"); auto b=parseStatement(); return std::make_unique<ast::WhileStmt>(std::move(c),std::move(b),k.line,k.column); }
    if(match(TokenType::KW_FOR)) { Token k=previous(); consume(TokenType::LPAREN,"expected '(' after for"); ast::StmtPtr init; if(!check(TokenType::SEMICOLON)) init=parseForInit(); consume(TokenType::SEMICOLON,"expected ';' after for initializer"); ast::ExprPtr cond; if(!check(TokenType::SEMICOLON)) cond=parseExpression(); consume(TokenType::SEMICOLON,"expected ';' after for condition"); ast::StmtPtr post; if(!check(TokenType::RPAREN)) post=parseForPost(); consume(TokenType::RPAREN,"expected ')' after for clauses"); auto body=parseStatement(); return std::make_unique<ast::ForStmt>(std::move(init),std::move(cond),std::move(post),std::move(body),k.line,k.column); }
    if(match(TokenType::KW_RETURN)) { Token k=previous(); ast::ExprPtr e; if(!check(TokenType::SEMICOLON)) e=parseExpression(); consume(TokenType::SEMICOLON,"expected ';' after return"); return std::make_unique<ast::ReturnStmt>(std::move(e),k.line,k.column); }
    if(match(TokenType::KW_PRINT)) { Token k=previous(); auto e=parseExpression(); consume(TokenType::SEMICOLON,"expected ';' after print"); return std::make_unique<ast::PrintStmt>(std::move(e),k.line,k.column); }
    if(match(TokenType::KW_BREAK)) { Token k=previous(); consume(TokenType::SEMICOLON,"expected ';' after break"); return std::make_unique<ast::BreakStmt>(k.line,k.column); }
    if(match(TokenType::KW_CONTINUE)) { Token k=previous(); consume(TokenType::SEMICOLON,"expected ';' after continue"); return std::make_unique<ast::ContinueStmt>(k.line,k.column); }
    if(startsExpression(peek().type)) { Token k=peek(); auto lhs=parseExpression(); if(match(TokenType::ASSIGN)) { if(!ast::isLValue(lhs.get()) || groupedExpressions_.count(lhs.get())) syntax(previous(),"left side of assignment must be an unparenthesized variable or array element"); auto rhs=parseExpression(); consume(TokenType::SEMICOLON,"expected ';' after assignment"); return std::make_unique<ast::AssignStmt>(std::move(lhs),std::move(rhs),k.line,k.column); } consume(TokenType::SEMICOLON,"expected ';' after expression"); return std::make_unique<ast::ExprStmt>(std::move(lhs),k.line,k.column); }
    syntax(peek(),"expected statement"); if(!atEnd()) advance(); return nullptr;
}
ast::StmtPtr Parser::parseForInit() {
    if(isTypeToken(peek().type)) { Type t=parseType(); Token n=consume(TokenType::IDENT,"expected for variable name"); return std::unique_ptr<ast::Stmt>(parseVarOrArray(t,n,false).release()); }
    Token k=peek(); auto lhs=parseExpression(); if(!ast::isLValue(lhs.get()) || groupedExpressions_.count(lhs.get())) syntax(k,"for initializer target must be an unparenthesized variable or array element"); if(!match(TokenType::ASSIGN)) syntax(peek(),"for initializer assignment requires '='"); auto rhs=parseExpression(); return std::make_unique<ast::AssignStmt>(std::move(lhs),std::move(rhs),k.line,k.column);
}
ast::StmtPtr Parser::parseForPost() { Token k=peek(); auto lhs=parseExpression(); if(match(TokenType::ASSIGN)) { if(!ast::isLValue(lhs.get()) || groupedExpressions_.count(lhs.get())) syntax(k,"for post target must be an unparenthesized variable or array element"); auto rhs=parseExpression(); return std::make_unique<ast::AssignStmt>(std::move(lhs),std::move(rhs),k.line,k.column); } if(ast::isa<ast::PostfixExpr>(lhs.get())) return std::make_unique<ast::ExprStmt>(std::move(lhs),k.line,k.column); syntax(peek(),"for post clause must be assignment or ++/--"); return std::make_unique<ast::ExprStmt>(std::move(lhs),k.line,k.column); }
bool Parser::startsExpression(TokenType t) const { return t==TokenType::INT_LIT||t==TokenType::FLOAT_LIT||t==TokenType::KW_TRUE||t==TokenType::KW_FALSE||t==TokenType::IDENT||t==TokenType::LPAREN||t==TokenType::KW_NOT||t==TokenType::MINUS; }
ast::ExprPtr Parser::parseExpression(){ return parseOr(); }
ast::ExprPtr Parser::parseOr(){ auto e=parseAnd(); while(match(TokenType::KW_OR)){Token o=previous();auto r=parseAnd();e=std::make_unique<ast::BinaryExpr>(o.type,std::move(e),std::move(r),o.line,o.column);}return e;}
ast::ExprPtr Parser::parseAnd(){auto e=parseEquality();while(match(TokenType::KW_AND)){Token o=previous();auto r=parseEquality();e=std::make_unique<ast::BinaryExpr>(o.type,std::move(e),std::move(r),o.line,o.column);}return e;}
ast::ExprPtr Parser::parseEquality(){auto e=parseRelational();while(check(TokenType::EQ)||check(TokenType::NEQ)){Token o=advance();auto r=parseRelational();e=std::make_unique<ast::BinaryExpr>(o.type,std::move(e),std::move(r),o.line,o.column);}return e;}
ast::ExprPtr Parser::parseRelational(){auto e=parseAdd();while(check(TokenType::LT)||check(TokenType::GT)||check(TokenType::LTE)||check(TokenType::GTE)){Token o=advance();auto r=parseAdd();e=std::make_unique<ast::BinaryExpr>(o.type,std::move(e),std::move(r),o.line,o.column);}return e;}
ast::ExprPtr Parser::parseAdd(){auto e=parseMultiply();while(check(TokenType::PLUS)||check(TokenType::MINUS)){Token o=advance();auto r=parseMultiply();e=std::make_unique<ast::BinaryExpr>(o.type,std::move(e),std::move(r),o.line,o.column);}return e;}
ast::ExprPtr Parser::parseMultiply(){auto e=parseUnary();while(check(TokenType::MUL)||check(TokenType::DIV)||check(TokenType::MOD)){Token o=advance();auto r=parseUnary();e=std::make_unique<ast::BinaryExpr>(o.type,std::move(e),std::move(r),o.line,o.column);}return e;}
ast::ExprPtr Parser::parseUnary(){if(check(TokenType::KW_NOT)||check(TokenType::MINUS)){Token o=advance();auto e=parseUnary();return std::make_unique<ast::UnaryExpr>(o.type,std::move(e),o.line,o.column);}return parsePostfix();}
ast::ExprPtr Parser::parsePostfix(){auto e=parsePrimary();while(check(TokenType::INCREMENT)||check(TokenType::DECREMENT)){Token o=advance();if(groupedExpressions_.count(e.get()))syntax(o,"parenthesized expression cannot be used with postfix ++/--");e=std::make_unique<ast::PostfixExpr>(o.type,std::move(e),o.line,o.column);}return e;}
ast::ExprPtr Parser::parsePrimary(){
    if(match(TokenType::INT_LIT)){Token t=previous();long long v=0;try{v=std::stoll(t.value);}catch(...){syntax(t,"integer literal too large");}return ast::Literal::Int(v,t.line,t.column);}
    if(match(TokenType::FLOAT_LIT)){Token t=previous();return ast::Literal::Float(t.line,t.column);}
    if(match(TokenType::KW_TRUE)){Token t=previous();return ast::Literal::Bool(true,t.line,t.column);} if(match(TokenType::KW_FALSE)){Token t=previous();return ast::Literal::Bool(false,t.line,t.column);}
    if(match(TokenType::IDENT)){Token n=previous(); if(match(TokenType::LPAREN)){std::vector<ast::ExprPtr> args;if(!check(TokenType::RPAREN)){do{args.push_back(parseExpression());}while(match(TokenType::COMMA));}consume(TokenType::RPAREN,"expected ')' after arguments");return std::make_unique<ast::CallExpr>(n.value,std::move(args),n.line,n.column);} if(match(TokenType::LBRACK)){auto idx=parseExpression();consume(TokenType::RBRACK,"expected ']' after index");return std::make_unique<ast::ArrayAccess>(n.value,std::move(idx),n.line,n.column);}return std::make_unique<ast::Identifier>(n.value,n.line,n.column);}
    if(match(TokenType::LPAREN)){auto e=parseExpression();consume(TokenType::RPAREN,"expected ')' after expression");groupedExpressions_.insert(e.get());return e;}
    syntax(peek(),"expected expression");Token t=peek();if(!atEnd())advance();return ast::Literal::Int(0,t.line,t.column);
}
ast::ExprPtr Parser::parseArrayInit(){Token b=consume(TokenType::LBRACE,"expected '{' for array initializer");std::vector<ast::ExprPtr> es;if(!check(TokenType::RBRACE)){do{es.push_back(parseExpression());}while(match(TokenType::COMMA));}consume(TokenType::RBRACE,"expected '}' after array initializer");return std::make_unique<ast::ArrayInit>(std::move(es),b.line,b.column);}
