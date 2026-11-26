#include <iostream>
#include <string>
#include "ast_printer.hpp"

using namespace ast;

static int failed = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::cout << "  FAIL: " #cond " (line " << __LINE__ << ")\n"; ++failed; } } while (0)
#define CHECK_EQ(a, b) do { std::string _a = (a), _b = (b); if (_a != _b) { \
    std::cout << "  FAIL line " << __LINE__ << "\n--- got ---\n" << _a << "--- expected ---\n" << _b << "\n"; ++failed; } } while (0)

static ExprPtr I(long long v) { return Literal::Int(v, 1, 1); }
static ExprPtr B(bool v)      { return Literal::Bool(v, 1, 1); }
static ExprPtr Id(const char* n) { return std::make_unique<Identifier>(n, 1, 1); }
static ExprPtr Bin(TokenType op, ExprPtr l, ExprPtr r) {
    return std::make_unique<BinaryExpr>(op, std::move(l), std::move(r), 1, 1);
}
template <class... Ts> static std::vector<StmtPtr> stmts(Ts&&... xs) {
    std::vector<StmtPtr> v; (v.push_back(std::move(xs)), ...); return v;
}

static std::unique_ptr<Program> sample() {
    auto ifBody = std::make_unique<Block>(stmts(std::make_unique<PrintStmt>(Id("x"), 4, 9)), 3, 16);
    auto body = std::make_unique<Block>(stmts(
        std::make_unique<VarDecl>(Type::INT, "x", std::nullopt, I(10), 2, 5),
        std::make_unique<IfStmt>(Bin(TokenType::GT, Id("x"), I(5)), std::move(ifBody), nullptr, 3, 5),
        std::make_unique<ReturnStmt>(I(0), 6, 5)), 1, 12);
    std::vector<DeclPtr> decls;
    decls.push_back(std::make_unique<FunctionDecl>(Type::INT, "main",
                    std::vector<std::unique_ptr<Param>>{}, std::move(body), 1, 1));
    return std::make_unique<Program>(std::move(decls));
}

void test_guide_sample_structure() {
    auto p = sample();
    CHECK_EQ(toString(*p),
R"(Program
└── FunctionDecl(name=main, returnType=INT)
    └── Block
        ├── VarDecl(name=x, baseType=INT)
        │   └── [init] Literal(10)
        ├── IfStmt
        │   ├── [cond] BinaryExpr(GT)
        │   │   ├── Identifier(x)
        │   │   └── Literal(5)
        │   └── [then] Block
        │       └── PrintStmt
        │           └── Identifier(x)
        └── ReturnStmt
            └── Literal(0)
)");
}

void test_for_array_call_else() {
    auto assign = std::make_unique<AssignStmt>(
        std::make_unique<ArrayAccess>("a", Id("i"), 1, 1),
        [] { std::vector<ExprPtr> args; args.push_back(Id("i")); args.push_back(B(true));
             return ExprPtr(std::make_unique<CallExpr>("f", std::move(args), 1, 1)); }(), 1, 1);
    auto loop = std::make_unique<ForStmt>(
        std::make_unique<VarDecl>(Type::INT, "i", std::nullopt, I(0), 1, 1),
        Bin(TokenType::LT, Id("i"), I(3)),
        std::make_unique<ExprStmt>(std::make_unique<PostfixExpr>(TokenType::INCREMENT, Id("i"), 1, 1), 1, 1),
        std::move(assign), 1, 1);
    auto empty = std::make_unique<ForStmt>(nullptr, nullptr, nullptr, std::make_unique<BreakStmt>(1, 1), 1, 1);
    CHECK_EQ(toString(*loop),
R"(ForStmt
├── [init] VarDecl(name=i, baseType=INT)
│   └── [init] Literal(0)
├── [cond] BinaryExpr(LT)
│   ├── Identifier(i)
│   └── Literal(3)
├── [post] ExprStmt
│   └── PostfixExpr(INCREMENT)
│       └── Identifier(i)
└── [body] AssignStmt
    ├── [target] ArrayAccess(a)
    │   └── [index] Identifier(i)
    └── [value] CallExpr(f)
        ├── Identifier(i)
        └── Literal(true)
)");
    CHECK_EQ(toString(*empty), "ForStmt\n└── [body] BreakStmt\n");
}

void test_array_decl_and_init() {
    std::vector<ExprPtr> el; el.push_back(I(1)); el.push_back(I(2));
    VarDecl d(Type::INT, "a", 3, std::make_unique<ArrayInit>(std::move(el), 1, 1), 1, 1);
    CHECK(d.isArray());
    CHECK(d.declaredType() == Type::INT_ARRAY);
    CHECK_EQ(toString(d),
R"(VarDecl(name=a, baseType=INT, length=3)
└── [init] ArrayInit
    ├── Literal(1)
    └── Literal(2)
)");
    VarDecl s(Type::BOOL, "b", std::nullopt, nullptr, 1, 1);
    CHECK(!s.isArray());
    CHECK(s.declaredType() == Type::BOOL);
}

void test_helpers_and_defaults() {
    auto id = Id("x");
    CHECK(id->type == Type::ERROR_);              
    CHECK(isLValue(id.get()));
    auto lit = I(3);
    CHECK(!isLValue(lit.get()));
    CHECK(as<Identifier>(id.get()) != nullptr);
    CHECK(as<Literal>(id.get()) == nullptr);
    CHECK(!static_cast<Identifier*>(id.get())->symbolId.has_value());
    auto l = Literal::Int(7, 1, 1);
    CHECK(l->intValue() == 7 && l->literalType == Type::INT);
    auto lb = Literal::Bool(true, 1, 1);
    CHECK(lb->boolValue() && lb->literalType == Type::BOOL);
}

void test_annotated_print() {
    auto p = sample();
    auto* fn = static_cast<FunctionDecl*>(p->declarations[0].get());
    fn->symbolId = 0;
    auto* vd = static_cast<VarDecl*>(fn->body->items[0].get());
    vd->symbolId = 1;
    vd->init->type = Type::INT;
    std::string s = toString(*p, true);
    CHECK(s.find("FunctionDecl(name=main, returnType=INT) {sym=0}") != std::string::npos);
    CHECK(s.find("VarDecl(name=x, baseType=INT) {sym=1}") != std::string::npos);
    CHECK(s.find("Literal(10) {type=INT}") != std::string::npos);
    CHECK(s.find("Identifier(x) {type=ERROR}") != std::string::npos);   
}

#define RUN(t) do { int before = failed; t(); \
    std::cout << (failed == before ? "PASSED  " : "FAILED  ") << #t << "\n"; } while (0)

int main() {
    RUN(test_guide_sample_structure);
    RUN(test_for_array_call_else);
    RUN(test_array_decl_and_init);
    RUN(test_helpers_and_defaults);
    RUN(test_annotated_print);
    std::cout << (failed ? "\nSOME TESTS FAILED\n" : "\nALL 5 TESTS PASSED\n");
    return failed ? 1 : 0;
}
