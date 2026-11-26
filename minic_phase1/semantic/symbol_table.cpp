#include "symbol_table.hpp"
#include <stdexcept>

SymbolTable::SymbolTable() {
    scopes_.emplace_back();
}

int SymbolTable::level() const {
    return static_cast<int>(scopes_.size()) - 1;
}

void SymbolTable::enterScope() {
    scopes_.emplace_back();
}

void SymbolTable::exitScope() {
    if (scopes_.size() == 1)
        throw std::runtime_error("Cannot exit global scope");
    scopes_.pop_back();   // نمادها در arena_ باقی می‌مانند؛ فقط نام‌ها از دید خارج می‌شوند
}

std::optional<SymbolId> SymbolTable::declareSymbol(Symbol symbol) {
    auto& current = scopes_.back();
    if (current.count(symbol.name)) return std::nullopt;
    symbol.scopeLevel = level();
    symbol.id = static_cast<SymbolId>(arena_.size());
    std::string key = symbol.name;
    current.emplace(std::move(key), symbol.id);
    arena_.push_back(std::move(symbol));
    return arena_.back().id;
}

bool SymbolTable::declare(Symbol symbol) {
    return declareSymbol(std::move(symbol)).has_value();
}

Symbol* SymbolTable::lookup(const std::string& name) {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) return &arena_[found->second];
    }
    return nullptr;
}

Symbol* SymbolTable::lookupCurrentScope(const std::string& name) {
    auto& current = scopes_.back();
    auto found = current.find(name);
    return found != current.end() ? &arena_[found->second] : nullptr;
}

Symbol* SymbolTable::byId(SymbolId id) {
    return (id >= 0 && static_cast<std::size_t>(id) < arena_.size()) ? &arena_[id] : nullptr;
}

const Symbol* SymbolTable::byId(SymbolId id) const {
    return (id >= 0 && static_cast<std::size_t>(id) < arena_.size()) ? &arena_[id] : nullptr;
}

std::size_t SymbolTable::symbolCount() const { return arena_.size(); }
