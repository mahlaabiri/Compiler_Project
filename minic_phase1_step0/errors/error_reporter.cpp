#include "error_reporter.hpp"

void ErrorReporter::report(const CompileError& error) {
    errors.push_back(error);
}

void ErrorReporter::report(ErrorKind kind, const std::string& message, int line, int column) {
    errors.emplace_back(kind, message, line, column);
}

bool ErrorReporter::hasErrors() const { return !errors.empty(); }

std::size_t ErrorReporter::count() const { return errors.size(); }

std::size_t ErrorReporter::count(ErrorKind kind) const {
    std::size_t n = 0;
    for (const auto& e : errors) {
        if (e.getKind() == kind) ++n;
    }
    return n;
}

const std::vector<CompileError>& ErrorReporter::all() const { return errors; }

void ErrorReporter::print(std::ostream& out) const {
    for (const auto& e : errors) {
        out << e.what() << "\n";
    }
}

void ErrorReporter::clear() { errors.clear(); }
