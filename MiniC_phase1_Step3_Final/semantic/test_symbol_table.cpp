#include <iostream>
#include <stdexcept>
#include <string>
#include "../semantic/symbol_table.hpp"

static int failed = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::cout << "  FAIL: " #cond " (line " << __LINE__ << ")\n"; ++failed; } } while (0)

static Symbol sym(const std::string& n, Type t = Type::INT,
                  SymbolKind k = SymbolKind::VAR) {
    return Symbol(n, t, k);
}

void test_declare_and_lookup() {
    SymbolTable st;
    CHECK(st.declare(sym("x")));
    CHECK(st.lookup("x") != nullptr);
    CHECK(st.lookup("x")->type == Type::INT);
}

void test_redeclare_same_scope() {
    SymbolTable st;
    CHECK(st.declare(sym("x")));
    CHECK(!st.declare(sym("x")));
}

void test_shadowing() {
    SymbolTable st;
    st.declare(sym("x", Type::INT));
    st.enterScope();
    CHECK(st.declare(sym("x", Type::BOOL)));
    CHECK(st.lookup("x")->type == Type::BOOL);
    st.exitScope();
    CHECK(st.lookup("x")->type == Type::INT);
}

void test_exit_scope_removes_symbols() {
    SymbolTable st;
    st.enterScope();
    st.declare(sym("y"));
    st.exitScope();
    CHECK(st.lookup("y") == nullptr);
}

void test_lookup_outer_scope() {
    SymbolTable st;
    st.declare(sym("g"));
    st.enterScope();
    st.enterScope();
    CHECK(st.lookup("g") != nullptr);
    CHECK(st.lookupCurrentScope("g") == nullptr);
}

void test_scope_level() {
    SymbolTable st;
    st.declare(sym("a"));
    st.enterScope();
    st.declare(sym("b"));
    CHECK(st.lookup("a")->scopeLevel == 0);
    CHECK(st.lookup("b")->scopeLevel == 1);
}

void test_cannot_exit_global() {
    SymbolTable st;
    bool thrown = false;
    try { st.exitScope(); } catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);
}

void test_function_symbol() {
    SymbolTable st;
    Symbol f("f", Type::INT, SymbolKind::FUNC);
    f.paramTypes = {Type::INT, Type::BOOL};
    CHECK(st.declare(f));
    CHECK((st.lookup("f")->paramTypes == std::vector<Type>{Type::INT, Type::BOOL}));
}

void test_array_symbol() {
    SymbolTable st;
    Symbol a("a", Type::INT_ARRAY, SymbolKind::VAR);
    a.arraySize = 10;
    st.declare(a);
    CHECK(st.lookup("a")->arraySize.value() == 10);
    CHECK(elementType(st.lookup("a")->type) == Type::INT);
}


void test_symbol_id_survives_exit_scope() {
    SymbolTable st;
    st.enterScope();
    auto id = st.declareSymbol(sym("y", Type::BOOL));
    CHECK(id.has_value());
    st.exitScope();
    CHECK(st.lookup("y") == nullptr);                 // نام دیگر دیده نمی‌شود
    CHECK(st.byId(*id) != nullptr);                   // ولی نماد برای AST/فاز ۲ هست
    CHECK(st.byId(*id)->type == Type::BOOL);
    CHECK(st.byId(*id)->scopeLevel == 1);
}

void test_shadowed_symbols_get_distinct_ids() {
    SymbolTable st;
    auto outer = st.declareSymbol(sym("x", Type::INT));
    st.enterScope();
    auto inner = st.declareSymbol(sym("x", Type::BOOL));
    CHECK(outer && inner && *outer != *inner);
    CHECK(st.byId(*outer)->type == Type::INT);
    CHECK(st.byId(*inner)->type == Type::BOOL);
    CHECK(st.lookup("x")->id == *inner);
}

void test_redeclare_returns_nullopt_and_pointer_stability() {
    SymbolTable st;
    auto a = st.declareSymbol(sym("a"));
    Symbol* p = st.lookup("a");
    for (int i = 0; i < 1000; ++i) st.declareSymbol(sym("v" + std::to_string(i)));
    CHECK(st.lookup("a") == p);                       // deque: اشاره‌گر پایدار می‌ماند
    CHECK(!st.declareSymbol(sym("a")).has_value());
    CHECK(a.has_value());
}

#define RUN(t) do { int before = failed; t(); \
    std::cout << (failed == before ? "PASSED  " : "FAILED  ") << #t << "\n"; } while (0)

int main() {
    RUN(test_declare_and_lookup);
    RUN(test_redeclare_same_scope);
    RUN(test_shadowing);
    RUN(test_exit_scope_removes_symbols);
    RUN(test_lookup_outer_scope);
    RUN(test_scope_level);
    RUN(test_cannot_exit_global);
    RUN(test_function_symbol);
    RUN(test_array_symbol);
    RUN(test_symbol_id_survives_exit_scope);
    RUN(test_shadowed_symbols_get_distinct_ids);
    RUN(test_redeclare_returns_nullopt_and_pointer_stability);
    std::cout << (failed ? "\nSOME TESTS FAILED\n" : "\nALL 12 TESTS PASSED\n");
    return failed ? 1 : 0;
}