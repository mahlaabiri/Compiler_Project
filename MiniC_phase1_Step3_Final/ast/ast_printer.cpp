#include "ast_printer.hpp"

#include <ostream>
#include <sstream>
#include <utility>
#include <vector>

namespace ast {

const char* typeName(Type t) {
    switch (t) {
        case Type::INT:        return "INT";
        case Type::BOOL:       return "BOOL";
        case Type::VOID_:      return "VOID";
        case Type::INT_ARRAY:  return "INT[]";
        case Type::BOOL_ARRAY: return "BOOL[]";
        case Type::FLOAT_:     return "FLOAT";
        case Type::ERROR_:     return "ERROR";
    }
    return "?";
}

namespace {

struct Child {
    const char* label;   // can be nullptr
    const Node* node;
};

std::string annot(const Node& n, bool on) {
    if (!on) return "";
    std::vector<std::string> parts;
    if (auto* e = dynamic_cast<const Expr*>(&n)) parts.push_back(std::string("type=") + typeName(e->type));
    std::optional<SymbolId> sid;
    switch (n.kind()) {
        case NodeKind::Identifier:   sid = static_cast<const Identifier&>(n).symbolId; break;
        case NodeKind::ArrayAccess:  sid = static_cast<const ArrayAccess&>(n).symbolId; break;
        case NodeKind::CallExpr:     sid = static_cast<const CallExpr&>(n).symbolId; break;
        case NodeKind::VarDecl:      sid = static_cast<const VarDecl&>(n).symbolId; break;
        case NodeKind::ConstDecl:    sid = static_cast<const ConstDecl&>(n).symbolId; break;
        case NodeKind::Param:        sid = static_cast<const Param&>(n).symbolId; break;
        case NodeKind::FunctionDecl: sid = static_cast<const FunctionDecl&>(n).symbolId; break;
        default: break;
    }
    if (sid) parts.push_back("sym=" + std::to_string(*sid));
    if (parts.empty()) return "";
    std::string s = " {";
    for (size_t i = 0; i < parts.size(); ++i) s += (i ? ", " : "") + parts[i];
    return s + "}";
}

std::string head(const Node& n) {
    std::ostringstream o;
    switch (n.kind()) {
        case NodeKind::Program:      o << "Program"; break;
        case NodeKind::VarDecl: {
            auto& d = static_cast<const VarDecl&>(n);
            o << "VarDecl(name=" << d.name << ", baseType=" << typeName(d.baseType);
            if (d.length) o << ", length=" << *d.length;
            o << ")";
            break;
        }
        case NodeKind::ConstDecl: {
            auto& d = static_cast<const ConstDecl&>(n);
            o << "ConstDecl(name=" << d.name << ", baseType=" << typeName(d.baseType) << ")";
            break;
        }
        case NodeKind::FunctionDecl: {
            auto& d = static_cast<const FunctionDecl&>(n);
            o << "FunctionDecl(name=" << d.name << ", returnType=" << typeName(d.returnType) << ")";
            break;
        }
        case NodeKind::Param: {
            auto& d = static_cast<const Param&>(n);
            o << "Param(name=" << d.name << ", type=" << typeName(d.type) << ")";
            break;
        }
        case NodeKind::Block:        o << "Block"; break;
        case NodeKind::AssignStmt:   o << "AssignStmt"; break;
        case NodeKind::IfStmt:       o << "IfStmt"; break;
        case NodeKind::WhileStmt:    o << "WhileStmt"; break;
        case NodeKind::ForStmt:      o << "ForStmt"; break;
        case NodeKind::ReturnStmt:   o << "ReturnStmt"; break;
        case NodeKind::PrintStmt:    o << "PrintStmt"; break;
        case NodeKind::ExprStmt:     o << "ExprStmt"; break;
        case NodeKind::BreakStmt:    o << "BreakStmt"; break;
        case NodeKind::ContinueStmt: o << "ContinueStmt"; break;
        case NodeKind::Literal: {
            auto& l = static_cast<const Literal&>(n);
            if (l.literalType == Type::BOOL) o << "Literal(" << (l.boolValue() ? "true" : "false") << ")";
            else if (l.literalType == Type::FLOAT_) o << "Literal(float)";
            else                             o << "Literal(" << l.intValue() << ")";
            break;
        }
        case NodeKind::Identifier:   o << "Identifier(" << static_cast<const Identifier&>(n).name << ")"; break;
        case NodeKind::ArrayAccess:  o << "ArrayAccess(" << static_cast<const ArrayAccess&>(n).name << ")"; break;
        case NodeKind::CallExpr:     o << "CallExpr(" << static_cast<const CallExpr&>(n).name << ")"; break;
        case NodeKind::BinaryExpr:   o << "BinaryExpr(" << tokenTypeName(static_cast<const BinaryExpr&>(n).op) << ")"; break;
        case NodeKind::UnaryExpr:    o << "UnaryExpr(" << tokenTypeName(static_cast<const UnaryExpr&>(n).op) << ")"; break;
        case NodeKind::PostfixExpr:  o << "PostfixExpr(" << tokenTypeName(static_cast<const PostfixExpr&>(n).op) << ")"; break;
        case NodeKind::ArrayInit:    o << "ArrayInit"; break;
    }
    return o.str();
}

std::vector<Child> children(const Node& n) {
    std::vector<Child> c;
    auto add = [&](const char* label, const Node* p) { if (p) c.push_back({label, p}); };
    switch (n.kind()) {
        case NodeKind::Program:
            for (auto& d : static_cast<const Program&>(n).declarations) add(nullptr, d.get());
            break;
        case NodeKind::VarDecl:   add("init", static_cast<const VarDecl&>(n).init.get()); break;
        case NodeKind::ConstDecl: add("init", static_cast<const ConstDecl&>(n).init.get()); break;
        case NodeKind::FunctionDecl: {
            auto& f = static_cast<const FunctionDecl&>(n);
            for (auto& p : f.params) add(nullptr, p.get());
            add(nullptr, f.body.get());
            break;
        }
        case NodeKind::Block:
            for (auto& s : static_cast<const Block&>(n).items) add(nullptr, s.get());
            break;
        case NodeKind::AssignStmt: {
            auto& a = static_cast<const AssignStmt&>(n);
            add("target", a.target.get()); add("value", a.value.get());
            break;
        }
        case NodeKind::IfStmt: {
            auto& s = static_cast<const IfStmt&>(n);
            add("cond", s.cond.get()); add("then", s.thenStmt.get()); add("else", s.elseStmt.get());
            break;
        }
        case NodeKind::WhileStmt: {
            auto& s = static_cast<const WhileStmt&>(n);
            add("cond", s.cond.get()); add("body", s.body.get());
            break;
        }
        case NodeKind::ForStmt: {
            auto& s = static_cast<const ForStmt&>(n);
            add("init", s.init.get()); add("cond", s.cond.get());
            add("post", s.post.get()); add("body", s.body.get());
            break;
        }
        case NodeKind::ReturnStmt: add(nullptr, static_cast<const ReturnStmt&>(n).value.get()); break;
        case NodeKind::PrintStmt:  add(nullptr, static_cast<const PrintStmt&>(n).expr.get()); break;
        case NodeKind::ExprStmt:   add(nullptr, static_cast<const ExprStmt&>(n).expr.get()); break;
        case NodeKind::ArrayAccess: add("index", static_cast<const ArrayAccess&>(n).index.get()); break;
        case NodeKind::CallExpr:
            for (auto& a : static_cast<const CallExpr&>(n).args) add(nullptr, a.get());
            break;
        case NodeKind::BinaryExpr: {
            auto& b = static_cast<const BinaryExpr&>(n);
            add(nullptr, b.left.get()); add(nullptr, b.right.get());
            break;
        }
        case NodeKind::UnaryExpr:   add(nullptr, static_cast<const UnaryExpr&>(n).operand.get()); break;
        case NodeKind::PostfixExpr: add(nullptr, static_cast<const PostfixExpr&>(n).operand.get()); break;
        case NodeKind::ArrayInit:
            for (auto& e : static_cast<const ArrayInit&>(n).elements) add(nullptr, e.get());
            break;
        default: break;
    }
    return c;
}

void walk(std::ostream& out, const Node& n, const std::string& prefix, bool isLast,
          bool isRoot, const char* label, bool ann) {
    out << prefix;
    if (!isRoot) out << (isLast ? "└── " : "├── ");
    if (label) out << "[" << label << "] ";
    out << head(n) << annot(n, ann) << "\n";
    auto kids = children(n);
    std::string childPrefix = prefix + (isRoot ? "" : (isLast ? "    " : "│   "));
    for (size_t i = 0; i < kids.size(); ++i)
        walk(out, *kids[i].node, childPrefix, i + 1 == kids.size(), false, kids[i].label, ann);
}

}  // namespace

void print(std::ostream& out, const Node& root, bool annotations) {
    walk(out, root, "", true, true, nullptr, annotations);
}

std::string toString(const Node& root, bool annotations) {
    std::ostringstream o;
    print(o, root, annotations);
    return o.str();
}

}  
