#ifndef SYMBOL_TABLE_HPP
#define SYMBOL_TABLE_HPP

#include <deque>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "symbol.hpp"

class SymbolTable {
public:
    SymbolTable();

    int  level() const;
    void enterScope();
    void exitScope();                        // روی حوزه سراسری throw می‌کند (باگ برنامه‌نویسی)

    // ثبت نماد در حوزه فعلی. اگر نام در همین حوزه تکراری باشد nullopt برمی‌گرداند
    // (پیام خطا را Type Checker می‌سازد). در غیر این صورت SymbolId پایدار نماد.
    std::optional<SymbolId> declareSymbol(Symbol symbol);

    // سازگار با نسخه قبلی: true اگر ثبت شد.
    bool declare(Symbol symbol);

    // از داخلی‌ترین حوزه به بیرون (shadowing)؛ nullptr اگر پیدا نشد
    Symbol* lookup(const std::string& name);
    Symbol* lookupCurrentScope(const std::string& name);

    // دسترسی با شناسه، حتی بعد از خروج از حوزه (برای فاز ۲ و AST حاشیه‌نویسی‌شده)
    Symbol*       byId(SymbolId id);
    const Symbol* byId(SymbolId id) const;
    std::size_t   symbolCount() const;

private:
    // آرشیو دائمی: deque تا اشاره‌گرهای Symbol* با افزودن نماد جدید بی‌اعتبار نشوند.
    std::deque<Symbol> arena_;
    // هر حوزه: نام -> SymbolId؛ 0 = سراسری
    std::vector<std::unordered_map<std::string, SymbolId>> scopes_;
};

#endif
