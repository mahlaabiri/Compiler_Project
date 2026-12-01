#include "type_checker.hpp"
#include <algorithm>
#include <climits>
#include <limits>

TypeChecker::TypeChecker(ErrorReporter& e):errors_(e){}
void TypeChecker::error(const ast::Node* n,const std::string& m){errors_.report(ErrorKind::Semantic,m,n?n->line:1,n?n->column:1);}
bool TypeChecker::check(ast::Program& p){
    predeclareFunctions(p);
    for(auto& d:p.declarations) if(d) checkDecl(*d);
    return !errors_.hasErrors();
}
void TypeChecker::predeclareFunctions(ast::Program& p){
    for(auto& d:p.declarations){auto* f=ast::as<ast::FunctionDecl>(d.get());if(!f)continue;
        Symbol s(f->name,f->returnType,SymbolKind::FUNC);s.line=f->line;s.column=f->column;
        for(auto& a:f->params)s.paramTypes.push_back(a->type);
        auto id=symbols_.declareSymbol(std::move(s)); if(!id) error(f,"redefinition of '"+f->name+"'"); else f->symbolId=*id;
    }
}
void TypeChecker::checkDecl(ast::Decl& d){
    if(auto* v=ast::as<ast::VarDecl>(&d))checkVar(*v,true);
    else if(auto* c=ast::as<ast::ConstDecl>(&d))checkConst(*c,true);
    else if(auto* f=ast::as<ast::FunctionDecl>(&d))checkFunction(*f);
}
void TypeChecker::checkVar(ast::VarDecl& d,bool global){
    if(d.baseType!=Type::INT&&d.baseType!=Type::BOOL){error(&d,"variable must have type int or bool");return;}
    if(d.isArray()){
        if(*d.length<1||*d.length>INT_MAX){error(&d,"array length must be in range 1..2147483647");}
        if(d.init&&!ast::isa<ast::ArrayInit>(d.init.get()))error(&d,"array initializer must use braces");
    } else if(d.init&&ast::isa<ast::ArrayInit>(d.init.get())) error(&d,"scalar variable cannot use an array initializer");
    Symbol s(d.name,d.declaredType(),SymbolKind::VAR);s.line=d.line;s.column=d.column;if(d.isArray()&&*d.length>=1&&*d.length<=INT_MAX)s.arraySize=(int)*d.length;
    auto id=symbols_.declareSymbol(std::move(s));if(!id){error(&d,"redefinition of '"+d.name+"' in the same scope");return;}d.symbolId=*id;
    if(d.init){
        // A variable is visible in its own initializer, but reading it before
        // initialization is complete is rejected (e.g. int x = x;).
        if(d.symbolId) initializingSymbols_.insert(*d.symbolId);
        Type it=Type::ERROR_;
        if(d.isArray()){
            auto* ai=ast::as<ast::ArrayInit>(d.init.get());
            if(!ai){ if(d.symbolId) initializingSymbols_.erase(*d.symbolId); return; }
            if(ai->elements.size()>(std::size_t)std::max(0LL,*d.length))error(ai,"too many elements in array initializer");
            ai->type=arrayOf(d.baseType);
            for(auto& x:ai->elements){
                Type et=checkExpr(*x);
                if(et!=d.baseType&&et!=Type::ERROR_)error(x.get(),"array initializer element type does not match array type");
                if(global&&!constantValue(x.get()))error(x.get(),"global array initializer elements must be constant expressions");
            }
        } else {
            it=checkExpr(*d.init);
            if(it!=d.baseType&&it!=Type::ERROR_)error(d.init.get(),"initializer type does not match variable type");
        }
        if(d.symbolId) initializingSymbols_.erase(*d.symbolId);
        if(global && !d.isArray()){
            auto value=constantValue(d.init.get());
            if(!value)error(d.init.get(),"global variable initializer must be a constant expression");
        }
    }
}
void TypeChecker::checkConst(ast::ConstDecl& d,bool global){
    if(d.baseType!=Type::INT&&d.baseType!=Type::BOOL){error(&d,"constant must have type int or bool");return;}
    Type t=checkExpr(*d.init);if(t!=d.baseType&&t!=Type::ERROR_)error(d.init.get(),"constant initializer type does not match declared type");
    Symbol s(d.name,d.baseType,SymbolKind::CONST);s.line=d.line;s.column=d.column;
    auto value=constantValue(d.init.get());if(value&&*value>=INT_MIN&&*value<=INT_MAX)s.initValue=(int)*value;
    if(global&&!value)error(d.init.get(),"global constant initializer must be a constant expression");
    auto id=symbols_.declareSymbol(std::move(s));if(!id)error(&d,"redefinition of '"+d.name+"' in the same scope");else d.symbolId=*id;
}
void TypeChecker::checkFunction(ast::FunctionDecl& f){
    Symbol* fs=f.symbolId?symbols_.byId(*f.symbolId):nullptr;if(!fs)return;
    if(f.name=="main"&&(f.returnType!=Type::INT||!f.params.empty()))error(&f,"main must have signature int main() with no parameters");
    Type old=currentReturn_;currentReturn_=f.returnType;symbols_.enterScope();
    for(auto& p:f.params){Symbol s(p->name,p->type,SymbolKind::PARAM);s.line=p->line;s.column=p->column;auto id=symbols_.declareSymbol(std::move(s));if(!id)error(p.get(),"redefinition of parameter '"+p->name+"'");else p->symbolId=*id;}
    if(f.body)checkBlock(*f.body,false);
    if(f.returnType!=Type::VOID_&&!alwaysReturns(f.body.get()))error(&f,"non-void function may finish without returning a value");
    symbols_.exitScope();currentReturn_=old;
}
void TypeChecker::checkBlock(ast::Block& b,bool create){if(create)symbols_.enterScope();for(auto& s:b.items)if(s)checkStmt(*s);if(create)symbols_.exitScope();}
void TypeChecker::checkBody(ast::Stmt& s){if(ast::isa<ast::Block>(&s)){checkStmt(s);return;}symbols_.enterScope();checkStmt(s);symbols_.exitScope();}
void TypeChecker::checkStmt(ast::Stmt& s){
    if(auto* v=ast::as<ast::VarDecl>(&s)){checkVar(*v,false);return;} if(auto* c=ast::as<ast::ConstDecl>(&s)){checkConst(*c,false);return;}
    if(auto* b=ast::as<ast::Block>(&s)){checkBlock(*b,true);return;}
    if(auto* a=ast::as<ast::AssignStmt>(&s)){Type l=checkExpr(*a->target);Type r=checkExpr(*a->value);if(!ast::isLValue(a->target.get()))error(a->target.get(),"assignment target is not an lvalue");if(l!=r&&l!=Type::ERROR_&&r!=Type::ERROR_)error(&s,"assignment types do not match");if(auto* id=ast::as<ast::Identifier>(a->target.get())){if(id->symbolId){auto* sym=symbols_.byId(*id->symbolId);if(sym&&sym->kind==SymbolKind::CONST)error(id,"cannot assign to final variable '"+id->name+"'");}}return;}
    if(auto* i=ast::as<ast::IfStmt>(&s)){Type c=checkExpr(*i->cond);if(c!=Type::BOOL&&c!=Type::ERROR_)error(i->cond.get(),"if condition must have type bool");if(i->thenStmt)checkBody(*i->thenStmt);if(i->elseStmt)checkBody(*i->elseStmt);return;}
    if(auto* w=ast::as<ast::WhileStmt>(&s)){Type c=checkExpr(*w->cond);if(c!=Type::BOOL&&c!=Type::ERROR_)error(w->cond.get(),"while condition must have type bool");++loopDepth_;if(w->body)checkBody(*w->body);--loopDepth_;return;}
    if(auto* f=ast::as<ast::ForStmt>(&s)){symbols_.enterScope();if(f->init)checkStmt(*f->init);if(f->cond){Type c=checkExpr(*f->cond);if(c!=Type::BOOL&&c!=Type::ERROR_)error(f->cond.get(),"for condition must have type bool");}if(f->post)checkStmt(*f->post);++loopDepth_;if(f->body)checkBody(*f->body);--loopDepth_;symbols_.exitScope();return;}
    if(auto* r=ast::as<ast::ReturnStmt>(&s)){if(currentReturn_==Type::VOID_){if(r->value)error(&s,"void function cannot return a value");}else{if(!r->value)error(&s,"non-void function must return a value");else{Type t=checkExpr(*r->value);if(t!=currentReturn_&&t!=Type::ERROR_)error(r->value.get(),"return type does not match function return type");}}return;}
    if(auto* p=ast::as<ast::PrintStmt>(&s)){Type t=checkExpr(*p->expr);if(t!=Type::INT&&t!=Type::BOOL&&t!=Type::ERROR_)error(p,"print accepts only int or bool");return;}
    if(auto* e=ast::as<ast::ExprStmt>(&s)){Type t=checkExpr(*e->expr,true);if(t==Type::FLOAT_)error(e->expr.get(),"floating-point values are not supported (MiniC has only int and bool)");return;}
    if(ast::isa<ast::BreakStmt>(&s)||ast::isa<ast::ContinueStmt>(&s)){if(loopDepth_==0)error(&s,ast::isa<ast::BreakStmt>(&s)?"break is allowed only inside a loop":"continue is allowed only inside a loop");return;}
}
Type TypeChecker::lookupName(const std::string& n,const ast::Node* w,std::optional<SymbolId>& id,bool){Symbol* s=symbols_.lookup(n);if(!s){error(w,"use of undeclared identifier '"+n+"'");return Type::ERROR_;}id=s->id;return s->type;}
Type TypeChecker::checkExpr(ast::Expr& e,bool allowVoid){
    if(auto* l=ast::as<ast::Literal>(&e)){e.type=l->literalType;if(l->literalType==Type::INT){long long v=l->intValue();if(v<INT_MIN||v>INT_MAX)error(l,"integer literal is outside signed 32-bit range");}return e.type;}
    if(auto* id=ast::as<ast::Identifier>(&e)){
        Type t=lookupName(id->name,id,id->symbolId);
        if(id->symbolId){
            const Symbol* symbol=symbols_.byId(*id->symbolId);
            if(initializingSymbols_.count(*id->symbolId)){
                error(id,"variable '"+id->name+"' is used in its own initializer before initialization is complete");
                return e.type=Type::ERROR_;
            }
            if(symbol && symbol->kind==SymbolKind::FUNC){
                error(id,"function name '"+id->name+"' cannot be used as a variable");
                return e.type=Type::ERROR_;
            }
        }
        if(isArray(t)) error(id,"array name requires an index");
        e.type=isArray(t)?Type::ERROR_:t;
        return e.type;
    }
    if(auto* a=ast::as<ast::ArrayAccess>(&e)){
        std::optional<SymbolId> sid;
        Type t=lookupName(a->name,a,sid);
        a->symbolId=sid;
        if(sid && initializingSymbols_.count(*sid))
            error(a,"array '"+a->name+"' is used in its own initializer before initialization is complete");
        Type ix=checkExpr(*a->index);
        if(ix!=Type::INT&&ix!=Type::ERROR_)error(a->index.get(),"array index must have type int");
        if(!isArray(t)){if(t!=Type::ERROR_)error(a,"'"+a->name+"' is not an array");e.type=Type::ERROR_;}
        else e.type=elementType(t);
        return e.type;
    }
    if(auto* c=ast::as<ast::CallExpr>(&e)){Symbol* s=symbols_.lookup(c->name);if(!s){error(c,"call to undefined function '"+c->name+"'");for(auto& a:c->args)checkExpr(*a);return e.type=Type::ERROR_;}c->symbolId=s->id;if(s->kind!=SymbolKind::FUNC){error(c,"'"+c->name+"' is not a function");for(auto& a:c->args)checkExpr(*a);return e.type=Type::ERROR_;}if(c->args.size()!=s->paramTypes.size())error(c,"function argument count mismatch");for(std::size_t i=0;i<c->args.size();++i){Type t=checkExpr(*c->args[i]);if(i<s->paramTypes.size()&&t!=s->paramTypes[i]&&t!=Type::ERROR_)error(c->args[i].get(),"function argument type mismatch");}if(s->type==Type::VOID_&&!allowVoid)error(c,"void function call cannot be used as an expression value");return e.type=s->type;}
    if(auto* b=ast::as<ast::BinaryExpr>(&e)){Type l=checkExpr(*b->left),r=checkExpr(*b->right);TokenType op=b->op;bool bad=false;Type out=Type::ERROR_;
        if(op==TokenType::PLUS||op==TokenType::MINUS||op==TokenType::MUL||op==TokenType::DIV||op==TokenType::MOD){bad=l!=Type::INT||r!=Type::INT;out=Type::INT;}
        else if(op==TokenType::LT||op==TokenType::GT||op==TokenType::LTE||op==TokenType::GTE){bad=l!=Type::INT||r!=Type::INT;out=Type::BOOL;}
        else if(op==TokenType::EQ||op==TokenType::NEQ){bad=l!=r||isArray(l)||l==Type::VOID_;out=Type::BOOL;}
        else {bad=l!=Type::BOOL||r!=Type::BOOL;out=Type::BOOL;}
        if(bad&&l!=Type::ERROR_&&r!=Type::ERROR_) error(b,"invalid operand types for binary operator");
        return e.type=(bad?Type::ERROR_:out);}
    if(auto* u=ast::as<ast::UnaryExpr>(&e)){if(u->op==TokenType::MINUS){if(auto* lit=ast::as<ast::Literal>(u->operand.get());lit&&lit->literalType==Type::INT&&lit->intValue()==2147483648LL){lit->type=Type::INT;return e.type=Type::INT;}}Type t=checkExpr(*u->operand);if(u->op==TokenType::MINUS){if(t!=Type::INT&&t!=Type::ERROR_)error(u,"unary '-' requires int");return e.type=t==Type::INT?Type::INT:Type::ERROR_;}if(t!=Type::BOOL&&t!=Type::ERROR_)error(u,"not requires bool");return e.type=t==Type::BOOL?Type::BOOL:Type::ERROR_;}
    if(auto* p=ast::as<ast::PostfixExpr>(&e)){Type t=checkExpr(*p->operand);if(!ast::isLValue(p->operand.get()))error(p,"++/-- operand must be an lvalue");if(t!=Type::INT&&t!=Type::ERROR_)error(p,"++/-- operand must have type int");if(auto* id=ast::as<ast::Identifier>(p->operand.get());id&&id->symbolId){auto* s=symbols_.byId(*id->symbolId);if(s&&s->kind==SymbolKind::CONST)error(p,"cannot modify final variable");}return e.type=t==Type::INT?Type::INT:Type::ERROR_;}
    if(auto* ai=ast::as<ast::ArrayInit>(&e)){for(auto& x:ai->elements)checkExpr(*x);error(ai,"array initializer is valid only in an array declaration");return e.type=Type::ERROR_;}
    return e.type=Type::ERROR_;
}
bool TypeChecker::alwaysReturns(const ast::Stmt* s) const {if(!s)return false;if(ast::isa<ast::ReturnStmt>(s))return true;if(auto* b=ast::as<ast::Block>(s)){for(auto& x:b->items)if(alwaysReturns(x.get()))return true;return false;}if(auto* i=ast::as<ast::IfStmt>(s))return i->elseStmt&&alwaysReturns(i->thenStmt.get())&&alwaysReturns(i->elseStmt.get());return false;}
std::optional<long long> TypeChecker::constantValue(ast::Expr* e){if(!e)return std::nullopt;if(auto* l=ast::as<ast::Literal>(e)){if(l->literalType==Type::FLOAT_)return std::nullopt;}if(auto* l=ast::as<ast::Literal>(e))return l->literalType==Type::INT?std::optional<long long>(l->intValue()):std::optional<long long>(l->boolValue()?1:0);if(auto* id=ast::as<ast::Identifier>(e)){if(id->symbolId){auto* s=symbols_.byId(*id->symbolId);if(s&&s->kind==SymbolKind::CONST&&s->initValue)return *s->initValue;}return std::nullopt;}if(auto* u=ast::as<ast::UnaryExpr>(e)){auto v=constantValue(u->operand.get());if(!v)return{};if(u->op==TokenType::MINUS)return -*v;if(u->op==TokenType::KW_NOT)return !*v;}if(auto* b=ast::as<ast::BinaryExpr>(e)){auto x=constantValue(b->left.get()),y=constantValue(b->right.get());if(!x||!y)return{};switch(b->op){case TokenType::PLUS:return *x+*y;case TokenType::MINUS:return *x-*y;case TokenType::MUL:return *x**y;case TokenType::DIV:if(*y)return *x / *y;return{};case TokenType::MOD:if(*y)return *x % *y;return{};case TokenType::EQ:return *x==*y;case TokenType::NEQ:return *x!=*y;case TokenType::LT:return *x<*y;case TokenType::GT:return *x>*y;case TokenType::LTE:return *x<=*y;case TokenType::GTE:return *x>=*y;case TokenType::KW_AND:return *x&&*y;case TokenType::KW_OR:return *x||*y;default:return{};}}return{};}
