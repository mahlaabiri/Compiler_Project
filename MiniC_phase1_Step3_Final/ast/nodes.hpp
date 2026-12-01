#ifndef NODES_HPP
#define NODES_HPP

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../lexer/tokens.hpp"      // TokenType
#include "../semantic/symbol.hpp"   // SymbolId
#include "../semantic/types.hpp"    // Type, arrayOf, ...

namespace ast {

enum class NodeKind {
    Program,
    // declarations
    VarDecl, ConstDecl, FunctionDecl, Param,
    // statements
    Block, AssignStmt, IfStmt, WhileStmt, ForStmt, ReturnStmt, PrintStmt,
    ExprStmt, BreakStmt, ContinueStmt,
    // expressions
    Literal, Identifier, ArrayAccess, CallExpr, BinaryExpr, UnaryExpr,
    PostfixExpr, ArrayInit
};


struct Node {
    int line;
    int column;

    virtual ~Node() = default;
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    NodeKind kind() const { return kind_; }

protected:
    Node(NodeKind k, int ln, int col) : line(ln), column(col), kind_(k) {}

private:
    NodeKind kind_;
};

struct Stmt : Node {
protected:
    using Node::Node;
};

//  VarDecl/ConstDecl child of stmt
// FunctionDecl -> only global scope (not nested in a block)
struct Decl : Stmt {
protected:
    using Stmt::Stmt;
};

struct Expr : Node {
    Type type = Type::ERROR_;   // will be updated by semantic
protected:
    using Node::Node;
};

using StmtPtr = std::unique_ptr<Stmt>;
using DeclPtr = std::unique_ptr<Decl>;
using ExprPtr = std::unique_ptr<Expr>;

// helpers: isa / as / LValue
template <class T> bool isa(const Node* n) { return n && n->kind() == T::kKind; }
template <class T> T* as(Node* n) { return isa<T>(n) ? static_cast<T*>(n) : nullptr; }
template <class T> const T* as(const Node* n) { return isa<T>(n) ? static_cast<const T*>(n) : nullptr; }

struct Identifier;
struct ArrayAccess;


inline bool isLValue(const Node* n);

//  expressions
struct Literal final : Expr {
    static constexpr NodeKind kKind = NodeKind::Literal;

    std::variant<long long, bool> value;
    Type literalType;        

    static std::unique_ptr<Literal> Int(long long v, int ln, int col) {
        return std::unique_ptr<Literal>(new Literal(v, Type::INT, ln, col));
    }
    static std::unique_ptr<Literal> Bool(bool v, int ln, int col) {
        return std::unique_ptr<Literal>(new Literal(v, Type::BOOL, ln, col));
    }
    static std::unique_ptr<Literal> Float(int ln, int col) {
        return std::unique_ptr<Literal>(new Literal(0LL, Type::FLOAT_, ln, col));
    }
    long long intValue() const { return std::get<long long>(value); }
    bool      boolValue() const { return std::get<bool>(value); }

private:
    Literal(std::variant<long long, bool> v, Type lt, int ln, int col)
        : Expr(kKind, ln, col), value(v), literalType(lt) {}
};

struct Identifier final : Expr {
    static constexpr NodeKind kKind = NodeKind::Identifier;
    std::string name;
    std::optional<SymbolId> symbolId;

    Identifier(std::string n, int ln, int col)
        : Expr(kKind, ln, col), name(std::move(n)) {}
};

struct ArrayAccess final : Expr {
    static constexpr NodeKind kKind = NodeKind::ArrayAccess;
    std::string name;     
    ExprPtr index;
    std::optional<SymbolId> symbolId;

    ArrayAccess(std::string n, ExprPtr idx, int ln, int col)
        : Expr(kKind, ln, col), name(std::move(n)), index(std::move(idx)) {}
};

struct CallExpr final : Expr {
    static constexpr NodeKind kKind = NodeKind::CallExpr;
    std::string name;           // callee
    std::vector<ExprPtr> args;
    std::optional<SymbolId> symbolId;  

    CallExpr(std::string n, std::vector<ExprPtr> a, int ln, int col)
        : Expr(kKind, ln, col), name(std::move(n)), args(std::move(a)) {}
};

struct BinaryExpr final : Expr {
    static constexpr NodeKind kKind = NodeKind::BinaryExpr;
    TokenType op;               // PLUS MINUS MUL DIV MOD LT GT LTE GTE EQ NEQ KW_AND KW_OR
    ExprPtr left, right;

    BinaryExpr(TokenType o, ExprPtr l, ExprPtr r, int ln, int col)
        : Expr(kKind, ln, col), op(o), left(std::move(l)), right(std::move(r)) {}
};

struct UnaryExpr final : Expr {
    static constexpr NodeKind kKind = NodeKind::UnaryExpr;
    TokenType op;               //  KW_NOT یا MINUS
    ExprPtr operand;

    UnaryExpr(TokenType o, ExprPtr e, int ln, int col)
        : Expr(kKind, ln, col), op(o), operand(std::move(e)) {}
};

struct PostfixExpr final : Expr {
    static constexpr NodeKind kKind = NodeKind::PostfixExpr;
    TokenType op;               //  INCREMENT یا DECREMENT (postfix)
    ExprPtr operand;            

    PostfixExpr(TokenType o, ExprPtr e, int ln, int col)
        : Expr(kKind, ln, col), op(o), operand(std::move(e)) {}
};


struct ArrayInit final : Expr {
    static constexpr NodeKind kKind = NodeKind::ArrayInit;
    std::vector<ExprPtr> elements;

    ArrayInit(std::vector<ExprPtr> e, int ln, int col)
        : Expr(kKind, ln, col), elements(std::move(e)) {}
};

inline bool isLValue(const Node* n) { return isa<Identifier>(n) || isa<ArrayAccess>(n); }

//statements
struct Block final : Stmt {
    static constexpr NodeKind kKind = NodeKind::Block;
    std::vector<StmtPtr> items;     

    Block(std::vector<StmtPtr> i, int ln, int col)
        : Stmt(kKind, ln, col), items(std::move(i)) {}
};

struct AssignStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::AssignStmt;
    ExprPtr target;                 
    ExprPtr value;

    AssignStmt(ExprPtr t, ExprPtr v, int ln, int col)
        : Stmt(kKind, ln, col), target(std::move(t)), value(std::move(v)) {}
};

struct IfStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::IfStmt;
    ExprPtr cond;
    StmtPtr thenStmt;
    StmtPtr elseStmt;             

    IfStmt(ExprPtr c, StmtPtr t, StmtPtr e, int ln, int col)
        : Stmt(kKind, ln, col), cond(std::move(c)), thenStmt(std::move(t)), elseStmt(std::move(e)) {}
};

struct WhileStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::WhileStmt;
    ExprPtr cond;
    StmtPtr body;

    WhileStmt(ExprPtr c, StmtPtr b, int ln, int col)
        : Stmt(kKind, ln, col), cond(std::move(c)), body(std::move(b)) {}
};


struct ForStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::ForStmt;
    StmtPtr init;
    ExprPtr cond;
    StmtPtr post;
    StmtPtr body;

    ForStmt(StmtPtr i, ExprPtr c, StmtPtr p, StmtPtr b, int ln, int col)
        : Stmt(kKind, ln, col), init(std::move(i)), cond(std::move(c)),
          post(std::move(p)), body(std::move(b)) {}
};

struct ReturnStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::ReturnStmt;
    ExprPtr value;                

    ReturnStmt(ExprPtr v, int ln, int col)
        : Stmt(kKind, ln, col), value(std::move(v)) {}
};

struct PrintStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::PrintStmt;
    ExprPtr expr;

    PrintStmt(ExprPtr e, int ln, int col)
        : Stmt(kKind, ln, col), expr(std::move(e)) {}
};

struct ExprStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::ExprStmt;
    ExprPtr expr;

    ExprStmt(ExprPtr e, int ln, int col)
        : Stmt(kKind, ln, col), expr(std::move(e)) {}
};

struct BreakStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::BreakStmt;
    BreakStmt(int ln, int col) : Stmt(kKind, ln, col) {}
};

struct ContinueStmt final : Stmt {
    static constexpr NodeKind kKind = NodeKind::ContinueStmt;
    ContinueStmt(int ln, int col) : Stmt(kKind, ln, col) {}
};

// declarations

struct VarDecl final : Decl {
    static constexpr NodeKind kKind = NodeKind::VarDecl;
    Type baseType;                          // INT یا BOOL
    std::string name;
    std::optional<long long> length;       
    ExprPtr init;                           // can be nullptr 
    std::optional<SymbolId> symbolId;

    VarDecl(Type bt, std::string n, std::optional<long long> len, ExprPtr i, int ln, int col)
        : Decl(kKind, ln, col), baseType(bt), name(std::move(n)), length(len), init(std::move(i)) {}

    bool isArray() const { return length.has_value(); }
    Type declaredType() const { return isArray() ? arrayOf(baseType) : baseType; }
};

struct ConstDecl final : Decl {
    static constexpr NodeKind kKind = NodeKind::ConstDecl;
    Type baseType;                          // INT یا BOOL 
    std::string name;
    ExprPtr init;                           //  non-null
    std::optional<SymbolId> symbolId;

    ConstDecl(Type bt, std::string n, ExprPtr i, int ln, int col)
        : Decl(kKind, ln, col), baseType(bt), name(std::move(n)), init(std::move(i)) {}
};

struct Param final : Node {
    static constexpr NodeKind kKind = NodeKind::Param;
    Type type;                              // INT یا BOOL
    std::string name;
    std::optional<SymbolId> symbolId;

    Param(Type t, std::string n, int ln, int col)
        : Node(kKind, ln, col), type(t), name(std::move(n)) {}
};

struct FunctionDecl final : Decl {
    static constexpr NodeKind kKind = NodeKind::FunctionDecl;
    Type returnType;                        // INT، BOOL یا VOID_
    std::string name;
    std::vector<std::unique_ptr<Param>> params;
    std::unique_ptr<Block> body;
    std::optional<SymbolId> symbolId;

    FunctionDecl(Type rt, std::string n, std::vector<std::unique_ptr<Param>> p,
                 std::unique_ptr<Block> b, int ln, int col)
        : Decl(kKind, ln, col), returnType(rt), name(std::move(n)),
          params(std::move(p)), body(std::move(b)) {}
};

struct Program final : Node {
    static constexpr NodeKind kKind = NodeKind::Program;
    std::vector<DeclPtr> declarations;      // VarDecl / ConstDecl / FunctionDecl in order of appearance

    explicit Program(std::vector<DeclPtr> d, int ln = 1, int col = 1)
        : Node(kKind, ln, col), declarations(std::move(d)) {}
};

} 

#endif
