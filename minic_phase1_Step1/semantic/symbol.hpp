#ifndef SYMBOL_HPP
#define SYMBOL_HPP

#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "types.hpp"

// شناسه پایدار نماد: اندیس در آرشیو دائمی SymbolTable (با خروج از حوزه هرگز بی‌اعتبار نمی‌شود).
// گره‌های AST به‌جای Symbol* فقط SymbolId نگه می‌دارند.
using SymbolId = int;

enum class SymbolKind { VAR, CONST, FUNC, PARAM };

struct Symbol {
    SymbolId id = -1;                  // توسط SymbolTable::declareSymbol پر می‌شود
    std::string name;
    Type type = Type::ERROR_;          // برای تابع: نوع بازگشتی
    SymbolKind kind = SymbolKind::VAR;
    int scopeLevel = 0;                // 0 = سراسری
    std::optional<int> initValue;      // bool: true=1, false=0
    std::optional<int> arraySize;
    std::vector<Type> paramTypes;      // فقط برای FUNC (فقط INT/BOOL)
    int line = 0;
    int column = 0;                    // هماهنگ با Token و CompileError

    Symbol() = default;
    Symbol(std::string n, Type t, SymbolKind k)
        : name(std::move(n)), type(t), kind(k) {}
};

#endif