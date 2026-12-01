#ifndef COMPILE_ERROR_HPP
#define COMPILE_ERROR_HPP

#include <stdexcept>
#include <string>

enum class ErrorKind {
    Lexical,
    Syntax,
    Semantic
};

class CompileError : public std::runtime_error {
private:
    ErrorKind kind;
    std::string message;
    int line;
    int column;

    static std::string createErrorMessage(
        ErrorKind kind,
        const std::string& message,
        int line,
        int column
    );

    static std::string kindToString(ErrorKind kind);

public:
    CompileError(
        ErrorKind kind,
        const std::string& message,
        int line = -1,
        int column = -1
    );

    ErrorKind getKind() const;
    std::string getMessage() const;
    int getLine() const;
    int getColumn() const;
};

#endif
