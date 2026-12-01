# MiniC – Design Decisions (Step 0 + Revision 2)

> موارد ۱ تا ۹ همان فریز Step 0 هستند (بدون تغییر). موارد ۱۰ تا ۲۲ بعد از تطبیق AST، گرامر و فایل‌های Token/Error/Symbol اضافه شده‌اند.
> برچسب **[A]**: هم‌راستا با مشخصات پروژه/فایل‌های موجود، فقط ثبت می‌شود. برچسب **[B]**: انتخاب طراحی که رفتار را عوض می‌کند و طبق #9 باید هر سه نفر تأیید کنند.

1. **Logical operators:** رسمی = `and`/`or`/`not`. `&&`، `||`، `!` فقط alias واژگانی
   در Lexer و نگاشت به KW_AND/KW_OR/KW_NOT است.
2. **Error kinds:** `ErrorKind { Lexical, Syntax, Semantic }` (نه رشته آزاد).
3. **Error handling:** همه ماژول‌ها خطا را با `ErrorReporter::report` ثبت می‌کنند
   و ادامه می‌دهند. `CompileError` شیء خطا است و فقط برای مواردی که واقعاً باید
   متوقف شد throw می‌شود.
4. **Invalid input:** Lexer برای کاراکتر نامعتبر توکن `INVALID` تولید می‌کند،
   خطا را گزارش می‌دهد و ادامه می‌دهد. Parser توکن INVALID را بدون خطای تکراری رد می‌کند.
5. **Token.value:** همیشه lexeme خام. برای INT_LIT تبدیل به عدد (و بررسی
   محدوده ۳۲ بیتی) در Parser/AST انجام می‌شود.
6. **Assignment** یک statement است، نه expression.
7. **Type grammar:** `Type = int|bool` و `void` فقط در `ReturnType`؛ پس `void x;` از نظر نحوی رد می‌شود.
8. **Comments:** `//` و `/* */`؛ بلاک‌کامنت تودرتو نیست؛ بسته‌نشده => خطای واژگانی.
9. **Change policy:** بعد از فریز، تغییر Token/گرامر/AST فقط با اطلاع هر سه نفر.

## Revision 2 — AST، گرامر، Symbol

10. **[A] سبک AST:** C++17، فایل `ast/nodes.hpp` (namespace `ast`). پیمایش با `NodeKind` + `kind()`؛ Visitor نداریم.
    مالکیت فرزندان با `std::unique_ptr`؛ فرزند اختیاری = `nullptr` (نه `optional<unique_ptr>`).
    سلسله‌مراتب: `Node ← Stmt ← Decl ← {VarDecl, ConstDecl, FunctionDecl}`؛ `Expr ← {...}`؛ `Param` و `Program` مستقیم از `Node`.
    `Block.items` از نوع `vector<unique_ptr<Stmt>>` و `Program.declarations` از `vector<unique_ptr<Decl>>` است (نه `Node`).
11. **[B] SymbolId پایدار:** `using SymbolId = int` (در `symbol.hpp`). `SymbolTable` یک آرشیو دائمی (`std::deque<Symbol>`) دارد؛
    حوزه‌ها فقط نگاشت نام ← SymbolId‌اند و `exitScope` نمادها را پاک نمی‌کند. API جدید: `declareSymbol()` → `optional<SymbolId>`،
    `byId()`. API قبلی (`declare`، `lookup`، `lookupCurrentScope`) سازگار است و ۹ تست قبلی بدون تغییر پاس می‌شوند.
    دلیل: `Symbol*` بعد از خروج از حوزه بی‌اعتبار می‌شد. AST فقط `optional<SymbolId>` نگه می‌دارد (Identifier، ArrayAccess، CallExpr، VarDecl، ConstDecl، Param، FunctionDecl).
12. **[A] `++`/`--` فقط پسوندی** (`PostfixExpr`). `++x` خطای نحوی. عملوند باید LValue از نوع int و غیر-final باشد (Semantic). نتیجه‌ی عبارت int.
13. **[A] `break`/`continue`:** گره‌های `BreakStmt`/`ContinueStmt` (بدون فیلد). Semantic با شمارنده‌ی `loopDepth` فقط داخل while/for را می‌پذیرد.
14. **[A] آرایه‌ها:** `ArrayInit` (از `Expr` ارث می‌برد، فقط init یک VarDecl آرایه‌ای است). `{}` خالی مجاز؛ آرایه بدون مقدار اولیه مجاز؛
    عناصر نیامده صفر/false؛ تعداد عناصر ≤ طول؛ طول در `1..INT_MAX`. `final` برای آرایه ممنوع (گرامر آن را نمی‌پذیرد). پارامتر/بازگشتی آرایه‌ای و انتساب کل آرایه ممنوع.
    Parser تضمین می‌کند اسکالر هرگز `ArrayInit` و آرایه هرگز Expr معمولی نمی‌گیرد.
    `VarDecl.length` از نوع `optional<long long>` است و `isArray()` از روی آن محاسبه می‌شود (فیلد جدا نداریم)؛ `Symbol.arraySize` بعد از بررسی بازه به `int` می‌رود.
15. **[A] شکل ForStmt در AST:** `init` (VarDecl اسکالر یا AssignStmt یا null)، `cond` (null = همیشه true)، `post` (AssignStmt یا `ExprStmt{PostfixExpr}` یا null)،
    `body`. `init` و `post` هر دو `Stmt` هستند تا یکنواخت پیمایش شوند. `VarDecl` درون for نقطه‌ویرگول ندارد (در AST نقطه‌ویرگول جزو گره نیست).
16. **[B] سخت‌گیری گرامر:** (T1) بدنه‌ی if/else/while/for یک `EmbeddedStmt` است، یعنی تعریف متغیر/ثابت بدون Block مجاز نیست (`if (c) int x;` خطای نحوی)؛
    (T2) Init حلقه‌ی for فقط اسکالر تعریف می‌کند. دلیل: بدون T1 نام تعریف‌شده به حوزه‌ی بیرونی نشت می‌کرد.
17. **[A] گرامر پیاده‌سازی LL(1):** گرامر `docs/grammar.md` بخش ۱۰ (فاکتورگیری‌شده) مبنای Parser است. گرامر اولیه ۱۰ تعارض (۶ علت) داشت؛ نسخه‌ی جدید فقط dangling else دارد
    که با «else به نزدیک‌ترین if» حل می‌شود. ابزار `tools/ll1_check.py` و `docs/first_follow.md`. هر تغییر گرامر باید ابزار را دوباره اجرا کند و صفر تعارض جدید داشته باشد.
18. **[A] حوزه‌ها (Scope):** سراسری = سطح ۰. پارامترها و بدنه‌ی اصلی تابع **یک حوزه‌ی مشترک** (سطح ۱)؛ Checker برای `FunctionDecl.body` حوزه‌ی دوم باز نمی‌کند
    (`int f(int a){ int a; }` = تعریف دوباره). هر `Block` تودرتو و هر `for` (برای متغیر init) یک حوزه‌ی جدید. Blockهای تودرتو در AST flatten نمی‌شوند.
    Shadowing در حوزه‌ی تودرتو مجاز است.
    **[B] دید توابع:** Semantic در گذر اول امضای همه‌ی توابع را در سطح ۰ ثبت می‌کند، پس فراخوانی تابعی که بعداً در فایل تعریف شده مجاز است (و بازگشت متقابل بدون prototype کار می‌کند).
    متغیرها و ثابت‌های سراسری همچنان باید پیش از استفاده تعریف شوند (به ترتیب منبع). تعریف دوباره‌ی نام تابع/متغیر در سطح ۰ خطاست.
19. **[B] return در همه مسیرها:** تابع غیر-void باید با بررسی ساختاری `always_returns` در همه مسیرها return مقداردار داشته باشد، وگرنه خطای معنایی «missing return».
    قاعده: return = بله؛ Block = بله اگر یکی از دستورهایش بله باشد؛ if = بله فقط با else و هر دو شاخه بله؛ حلقه = خیر (حتی `while (true)`). تحلیل جریان کنترل کامل نیست.
    (جایگزین: فقط هشدار.) این مورد با «حداقل یک return» در نسخه‌ی اول یادداشت ۶ گرامر و «خارج از محدوده» در راهنمای AST اختلاف داشت.
20. **[A] IntLit:** Parser لکسم را با `long long` تبدیل می‌کند؛ اگر در `long long` نگنجد خطای نحوی «integer literal too large». Semantic بعد از اعمال منفی یکانی بازه‌ی ۳۲ بیتی را می‌سنجد؛
    `2147483648` فقط به‌عنوان عملوند مستقیم `-` مجاز است. `Literal` عدد را `long long` نگه می‌دارد. عدد چسبیده به حرف (`12ab`) = توکن INVALID.
21. **[A] عبارت‌ها و انتساب:** `x + 1 = 2;` خطای نحوی (سمت چپ LValue نیست). `ExprStmt` هر عبارتی را می‌پذیرد؛ فراخوانی تابع void فقط به‌صورت `ExprStmt` مجاز است
    (در عبارت، انتساب، شرط، print و آرگومان خطاست). `print` فقط int یا bool. `main` اختیاری است؛ اگر باشد باید `int main()` بدون پارامتر باشد.
    مقدار اولیه‌ی متغیر سراسری فقط عبارت ثابت (literal، عملگر روی literal، و `final`های سراسری قبلی؛ بدون فراخوانی) و مقدار آن برای ثابت‌ها در `Symbol.initValue` ذخیره می‌شود.
22. **[A] فرمت خطا:** `[LEXICAL|SYNTAX|SEMANTIC ERROR] Line L, Column C: message` (خروجی `CompileError::what()` و `ErrorReporter::print`).
    اگر خطای واژگانی یا نحوی وجود داشت، گذر معنایی روی AST ناقص اجرا نمی‌شود. فایل `error_بreporter.hpp` (حرف عربی «ب» در نام) تکراری و یکسان با `error_reporter.hpp` است و باید از مخزن حذف شود.
