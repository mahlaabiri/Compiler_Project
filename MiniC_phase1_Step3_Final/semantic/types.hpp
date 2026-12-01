#ifndef TYPES_HPP
#define TYPES_HPP

// نوع‌های MiniC. این فایل به هیچ فایل دیگری وابسته نیست (AST هم می‌تواند include کند).
enum class Type {
    INT,
    BOOL,
    VOID_,        // فقط نوع بازگشتی تابع (VOID با ماکروی ویندوز تداخل دارد)
    INT_ARRAY,
    BOOL_ARRAY,
    FLOAT_,       // فقط برای literal اعشاری نامعتبر؛ همیشه در Type Checker خطا می‌دهد
    ERROR_        // نوع نامعتبر/حاشیه‌نویسی‌نشده؛ مانع خطای زنجیره‌ای
};

inline bool isArray(Type t) {
    return t == Type::INT_ARRAY || t == Type::BOOL_ARRAY;
}

inline Type elementType(Type t) {
    if (t == Type::INT_ARRAY)  return Type::INT;
    if (t == Type::BOOL_ARRAY) return Type::BOOL;
    return Type::ERROR_;
}

inline Type arrayOf(Type t) {
    if (t == Type::INT)  return Type::INT_ARRAY;
    if (t == Type::BOOL) return Type::BOOL_ARRAY;
    return Type::ERROR_;
}

#endif