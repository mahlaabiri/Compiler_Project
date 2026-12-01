#ifndef MINIC_TYPE_CHECKER_HPP
#define MINIC_TYPE_CHECKER_HPP
#include "symbol_table.hpp"
#include "../ast/nodes.hpp"
#include "../errors/error_reporter.hpp"
#include <unordered_set>

class TypeChecker {
public:
    TypeChecker(ErrorReporter& errors);
    bool check(ast::Program& program);
    const SymbolTable& symbols() const { return symbols_; }
private:
    ErrorReporter& errors_; SymbolTable symbols_; Type currentReturn_ = Type::VOID_; int loopDepth_ = 0;
    std::unordered_set<SymbolId> initializingSymbols_;
    void error(const ast::Node* n,const std::string& msg);
    void predeclareFunctions(ast::Program& p);
    void checkDecl(ast::Decl& d); void checkVar(ast::VarDecl& d,bool global=false); void checkConst(ast::ConstDecl& d,bool global=false);
    void checkFunction(ast::FunctionDecl& f); void checkBlock(ast::Block& b,bool createScope=true); void checkStmt(ast::Stmt& s); void checkBody(ast::Stmt& s);
    Type checkExpr(ast::Expr& e,bool allowVoid=false); Type lookupName(const std::string& n,const ast::Node* where,std::optional<SymbolId>& id,bool wantArray=false);
    bool alwaysReturns(const ast::Stmt* s) const;
    std::optional<long long> constantValue(ast::Expr* e);
    bool isInt(Type t) const { return t==Type::INT; } bool isBool(Type t) const { return t==Type::BOOL; }
};
#endif
