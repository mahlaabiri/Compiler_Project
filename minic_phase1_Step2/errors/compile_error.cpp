#include "compile_error.hpp"
#include <sstream>

std::string CompileError::kindToString(ErrorKind kind) {
    switch (kind) {
        case ErrorKind::Lexical: return "LEXICAL";
        case ErrorKind::Syntax: return "SYNTAX";
        case ErrorKind::Semantic: return "SEMANTIC";
    }
    return "UNKNOWN";
}

std::string CompileError::createErrorMessage(
    ErrorKind kind,
    const std::string& message,
    int line,
    int column
) {
    std::ostringstream output;

    output << "[" << kindToString(kind) << " ERROR] ";

    if (line != -1) {
        output << "Line " << line;

        if (column != -1) {
            output << ", Column " << column;
        }

        output << ": ";
    }

    output << message;

    return output.str();
}

CompileError::CompileError(
    ErrorKind kind,
    const std::string& message,
    int line,
    int column
)
    : std::runtime_error(createErrorMessage(kind, message, line, column)),
      kind(kind),
      message(message),
      line(line),
      column(column) {}

ErrorKind CompileError::getKind() const {
    return kind;
}

std::string CompileError::getMessage() const {
    return message;
}

int CompileError::getLine() const {
    return line;
}

int CompileError::getColumn() const {
    return column;
}