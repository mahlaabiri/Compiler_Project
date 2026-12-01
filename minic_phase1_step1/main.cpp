#include <fstream>
#include <iostream>
#include <sstream>
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "semantic/type_checker.hpp"
#include "ast/ast_printer.hpp"

int main(int argc,char** argv){
    if(argc<2){std::cerr<<"Usage: minic <source-file> [--tokens] [--ast]\n";return 2;}
    std::ifstream in(argv[1]);if(!in){std::cerr<<"Cannot open file: "<<argv[1]<<"\n";return 2;}
    std::ostringstream buffer;buffer<<in.rdbuf();std::string source=buffer.str();ErrorReporter errors;
    Lexer lexer(source,errors);auto tokens=lexer.tokenize();
    bool showTokens=false,showAst=false;for(int i=2;i<argc;++i){std::string a=argv[i];if(a=="--tokens")showTokens=true;if(a=="--ast")showAst=true;}
    if(showTokens)for(const auto& t:tokens)std::cout<<t<<"\n";
    Parser parser(tokens,errors);auto program=parser.parse();
    // Keep TypeChecker alive: its SymbolTable owns the archive referenced by AST SymbolIds.
    std::unique_ptr<TypeChecker> checker;
    if(errors.count(ErrorKind::Lexical)==0&&errors.count(ErrorKind::Syntax)==0){checker=std::make_unique<TypeChecker>(errors);checker->check(*program);}
    if(showAst&&program){ast::print(std::cout,*program,true);}
    if(errors.hasErrors()){errors.print(std::cerr);return 1;}
    std::cout<<"MiniC: compilation successful.\n";return 0;
}
