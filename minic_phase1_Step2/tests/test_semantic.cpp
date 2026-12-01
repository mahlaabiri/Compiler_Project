#include <cassert>
#include "../semantic/type_checker.hpp"

static std::unique_ptr<ast::Program> makeProgram(bool wrongType) {
    std::vector<ast::StmtPtr> statements;
    if (wrongType) {
        statements.push_back(std::make_unique<ast::VarDecl>(
            Type::BOOL, "flag", std::nullopt, ast::Literal::Int(1, 2, 15), 2, 5));
    }
    statements.push_back(std::make_unique<ast::ReturnStmt>(ast::Literal::Int(0, 3, 12), 3, 5));
    auto body = std::make_unique<ast::Block>(std::move(statements), 1, 12);
    std::vector<std::unique_ptr<ast::Param>> params;
    auto function = std::make_unique<ast::FunctionDecl>(
        Type::INT, "main", std::move(params), std::move(body), 1, 1);
    std::vector<ast::DeclPtr> declarations;
    declarations.push_back(std::move(function));
    return std::make_unique<ast::Program>(std::move(declarations));
}

int main() {
    {
        ErrorReporter errors;
        auto program = makeProgram(false);
        TypeChecker checker(errors);
        assert(checker.check(*program));
        assert(!errors.hasErrors());
    }
    {
        ErrorReporter errors;
        auto program = makeProgram(true);
        TypeChecker checker(errors);
        assert(!checker.check(*program));
        assert(errors.count(ErrorKind::Semantic) == 1);
    }
    return 0;
}
