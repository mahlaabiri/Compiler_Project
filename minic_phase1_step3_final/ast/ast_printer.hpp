#ifndef AST_PRINTER_HPP
#define AST_PRINTER_HPP

#include <iosfwd>
#include <string>
#include "nodes.hpp"

namespace ast {

const char* typeName(Type t);

// annotations=false: parser output
// annotations=true : semantic output
std::string toString(const Node& root, bool annotations = false);
void print(std::ostream& out, const Node& root, bool annotations = false);

}  

#endif
