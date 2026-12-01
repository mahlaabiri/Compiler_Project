#ifndef ERROR_REPORTER_HPP
#define ERROR_REPORTER_HPP

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

#include "compile_error.hpp"

// جمع‌کننده خطاها: Lexer، Parser (panic mode) و Semantic به‌جای throw کردن و توقف،
// خطا را اینجا ثبت می‌کنند و کار را ادامه می‌دهند. main.py/main.cpp در پایان همه را چاپ می‌کند.
class ErrorReporter {
private:
    std::vector<CompileError> errors;

public:
    void report(const CompileError& error);
    void report(ErrorKind kind, const std::string& message, int line = -1, int column = -1);

    bool hasErrors() const;
    std::size_t count() const;
    std::size_t count(ErrorKind kind) const;
    const std::vector<CompileError>& all() const;

    void print(std::ostream& out) const;
    void clear();
};

#endif
