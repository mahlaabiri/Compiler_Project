# MiniC Grammar (EBNF) — نسخه‌ی بازبینی‌شده

> این فایل نسخه‌ی اصلاح‌شده‌ی `grammar.md` اولیه است. ساختار و بیشتر متن همان است؛
> تغییرها با برچسب **[R1…]** (اشکال واقعی) و **[T1…]** (سخت‌گیری طراحی) مشخص شده‌اند و
> در بخش ۹ فهرست شده‌اند. تحلیل LL(1) و جدول‌های FIRST/FOLLOW در `docs/first_follow.md` است
> و با `tools/ll1_check.cpp` تولید می‌شود (گرامر را عوض کردید، دوباره اجرا کنید).

## 1. Program Structure

Program        ::= { GlobalDecl | FunctionDecl }

GlobalDecl     ::= VarDecl | ConstDecl

## 2. Types and Declarations

Type           ::= "int" | "bool"

ReturnType     ::= Type | "void"

VarDecl        ::= VarDeclCore ";"

VarDeclCore    ::= ScalarVarDecl | ArrayVarDecl

ScalarVarDecl  ::= Type Ident [ "=" Expr ]

ArrayVarDecl   ::= Type Ident "[" IntLit "]" [ "=" ArrayInit ]

ConstDecl      ::= "final" Type Ident "=" Expr ";"

ArrayInit      ::= "{" [ Expr { "," Expr } ] "}"

## 3. Functions

FunctionDecl   ::= ReturnType Ident "(" [ ParamList ] ")" Block

ParamList      ::= Param { "," Param }

Param          ::= Type Ident

## 4. Blocks and Statements

Block          ::= "{" { Statement } "}"

Statement      ::= VarDecl
                 | ConstDecl
                 | NonDeclStmt

NonDeclStmt    ::= AssignStmt
                 | IfStmt
                 | WhileStmt
                 | ForStmt
                 | ReturnStmt
                 | PrintStmt
                 | BreakStmt
                 | ContinueStmt
                 | Block
                 | ExprStmt

AssignStmt     ::= LValue "=" Expr ";"

LValue         ::= Ident [ "[" Expr "]" ]

IfStmt         ::= "if" "(" Expr ")" Statement [ "else" Statement ]

WhileStmt      ::= "while" "(" Expr ")" Statement

ForStmt        ::= "for" "(" [ Init ] ";" [ Expr ] ";" [ Post ] ")" Statement

Init           ::= VarDeclCore
                 | LValue "=" Expr

Post           ::= LValue "++"
                 | LValue "--"
                 | LValue "=" Expr

ReturnStmt     ::= "return" [ Expr ] ";"

PrintStmt      ::= "print" Expr ";"

BreakStmt      ::= "break" ";"

ContinueStmt   ::= "continue" ";"

ExprStmt       ::= Expr ";"

## 5. Expressions

(بدون تغییر)

Expr           ::= OrExpr

OrExpr         ::= AndExpr { "or" AndExpr }

AndExpr        ::= EqExpr { "and" EqExpr }

EqExpr         ::= RelExpr { "==" RelExpr | "!=" RelExpr }

RelExpr        ::= AddExpr { "<" AddExpr | ">" AddExpr | "<=" AddExpr | ">=" AddExpr }

AddExpr        ::= MulExpr { "+" MulExpr | "-" MulExpr }

MulExpr        ::= UnaryExpr { "*" UnaryExpr | "/" UnaryExpr | "%" UnaryExpr }

UnaryExpr      ::= "not" UnaryExpr
                 | "-" UnaryExpr
                 | PostfixExpr

PostfixExpr    ::= Primary { "++" | "--" }

## 6. Primary Expressions

Primary        ::= IntLit
                 | "true"
                 | "false"
                 | Ident
                 | Ident "(" [ ArgList ] ")"
                 | Ident "[" Expr "]"
                 | "(" Expr ")"

ArgList        ::= Expr { "," Expr }

## 7. Lexical Elements

Ident          ::= Letter { Letter | Digit }
                   (به‌جز کلمات کلیدی)

IntLit         ::= Digit { Digit }
                   (عدد چسبیده به حرف، مثل `12ab`، یک توکن INVALID است — **[R9]**)

Letter         ::= "a".."z" | "A".."Z" | "_"

Digit          ::= "0".."9"

Keywords       ::= "int" | "bool" | "void" | "final" | "if" | "else"
                 | "while" | "for" | "return" | "print" | "true" | "false"
                 | "and" | "or" | "not" | "break" | "continue"

Whitespace     ::= " " | "\t" | "\r" | "\n"          (نادیده گرفته می‌شود)

LineComment    ::= "//" { any char except "\n" }
BlockComment   ::= "/*" { any char } "*/"            (بدون تودرتویی؛ بسته‌نشده = خطای واژگانی)

### 7.1 Logical operator spelling

شکل رسمی زبان: `and`, `or`, `not`.
معادل‌های واژگانی `&&`, `||`, `!` فقط در Lexer به همان توکن‌های
KW_AND / KW_OR / KW_NOT نگاشت می‌شوند (value همان lexeme اصلی می‌ماند)
و در گرامر وجود ندارند. `&` یا `|` تنها => خطای واژگانی (توکن INVALID).
`!=` همیشه یک توکن است (longest match)؛ `!` تنها = KW_NOT.

## 8. Notes (قراردادهای تفسیر گرامر)

1. **Assignment یک statement است نه expression.** پس `a = b = c;` و
   `x = (y = 2);` نحوی نامعتبرند. `=` در جدول اولویت فقط پایین‌ترین سطح است.
2. **AssignStmt و ExprStmt هر دو با Ident شروع می‌شوند** (conflict در LL(1)).
   راه‌حل Parser: ابتدا Expr را بخوان؛ اگر توکن بعدی `=` بود و نتیجه
   Identifier یا ArrayAccess بود => AssignStmt، وگرنه ExprStmt. اگر `=` آمد
   ولی سمت چپ LValue نبود (`x + 1 = 2;`) => خطای نحوی. (شکل رسمی LL(1) در بخش ۱۰.)
3. **GlobalDecl و FunctionDecl با `Type Ident` شروع می‌شوند.** Parser
   بعد از `Type Ident` به توکن بعدی نگاه می‌کند: `(` => تابع، وگرنه متغیر.
   `void` فقط می‌تواند شروع FunctionDecl باشد.
4. **Dangling else:** هر `else` به نزدیک‌ترین `if` بدون else وصل می‌شود.
   (تنها تعارض باقی‌مانده‌ی LL(1)؛ با انتخاب حریصانه حل می‌شود.)
5. **بازگشت چپ وجود ندارد.** عملگرهای دودویی با `{ ... }` (تکرار) نوشته شده‌اند
   و همگی چپ‌شرکت‌پذیرند (left-associative).
6. **قیدهای معنایی (نه نحوی)** که Type Checker باید چک کند:
   - `x++` / `x--`: عملوند باید LValue از نوع int و غیر-final باشد (`5++` و `(x)++` و `x++ ++` نحوی پذیرفته ولی معنایی رد می‌شوند).
   - `break` و `continue` فقط داخل while/for.
   - طول آرایه `IntLit` در بازه‌ی `1..2147483647`؛ تعداد عناصر ArrayInit نباید از طول بیشتر باشد؛ عناصر نیامده صفر/false هستند. `{}` خالی مجاز است.
   - **بازه‌ی IntLit [R7]:** Parser لکسم را با `long long` تبدیل می‌کند (اگر در long long نمی‌گنجد: خطای نحوی «integer literal too large»). Semantic مقدار را بعد از اعمال منفی یکانی به بازه‌ی ۳۲ بیتی می‌سنجد؛ پس خود `2147483648` فقط به‌عنوان عملوند مستقیم `-` مجاز است (`-2147483648` معتبر است).
   - **return در همه مسیرها [R6]:** تابع غیر-void باید در همه‌ی مسیرها return مقداردار داشته باشد؛ بررسی ساختاری ساده (`always_returns`): return = بله؛ Block = بله اگر یکی از دستورهایش بله باشد؛ if = بله فقط با else و هر دو شاخه بله؛ حلقه = خیر. این تحلیل جریان کنترل کامل نیست و خطای معنایی است.
   - آرایه به‌عنوان پارامتر/مقدار بازگشتی/عملوند کامل (بدون اندیس) پشتیبانی نمی‌شود؛ انتساب کل آرایه ممنوع است.
   - `ExprStmt` هر عبارتی را می‌پذیرد (مثل C)؛ فراخوانی تابع void فقط به‌صورت ExprStmt مجاز است.

## 9. فهرست تغییرها نسبت به نسخه‌ی اول

| برچسب | مشکل / تغییر | چرا |
|---|---|---|
| **R1** | `Primary` سه شاخه‌ی هم‌پیشوند با `Ident` دارد | تعارض LL(1)؛ در بخش ۱۰ فاکتور شد (`Ident [ "(" ... ")" \| "[" ... "]" ]`) |
| **R2** | `Post` سه شاخه‌ی هم‌پیشوند با `LValue` دارد | تعارض LL(1)؛ فاکتور: `LValue ( "++" \| "--" \| "=" Expr )` |
| **R3** | `VarDeclCore`: `ScalarVarDecl` و `ArrayVarDecl` هر دو با `Type Ident` شروع می‌شوند | تعارض LL(1)؛ فاکتور: بعد از `Type Ident` به `[` نگاه کن |
| **R4** | `Program`: `GlobalDecl` در برابر `FunctionDecl` با `Type Ident` | یادداشت ۳ بود ولی به‌صورت گرامر فاکتورشده نبود؛ بخش ۱۰ |
| **R5** | `Statement`: `AssignStmt` در برابر `ExprStmt` | یادداشت ۲ بود؛ بخش ۱۰ شکل `ExprOrAssign` را می‌دهد |
| **R6** | یادداشت ۶ «حداقل: یک return مقداردار» می‌گفت و با راهنمای AST (خارج از محدوده) ناسازگار بود | تصمیم تیم: بررسی ساختاری همه‌ی مسیرها (DECISIONS #19) |
| **R7** | مالک بررسی بازه‌ی IntLit و `-2147483648` نامشخص بود | تقسیم کار Parser/Semantic روشن شد |
| **R8** | تعارض dangling else در یادداشت‌ها فقط نام برده شده بود | به‌عنوان تعارض شناخته‌شده و حل‌شده ثبت شد (`first_follow.md`) |
| **R9** | `12ab` در گرامر واژگانی تعریف نشده بود | توکن INVALID |
| **T1** | (رفع شد در Step 3) بدنه‌ی if/while/for طبق PDF یک `Statement` است و تعریف متغیر/ثابت را می‌پذیرد (`if (c) int x;`) | برای جلوگیری از نشت نام، Type Checker برای هر بدنه‌ی غیر-Block یک حوزه‌ی جدا باز می‌کند؛ پس `x` بعد از if دیده نمی‌شود |
| **T2** | (رفع شد در Step 3) `Init` طبق PDF `VarDecl` است و آرایه را هم می‌پذیرد (`for (int a[3]; ...)`) | حوزه‌ی آرایه فقط خود حلقه است |



## 10. گرامر پیاده‌سازی (LL(1)، با یک توکن lookahead)

این بخش همان زبان بخش‌های ۱ تا ۶ است، فقط فاکتورگیری شده تا هر تابع Parser با دیدن **یک** توکن
شاخه‌ی خود را انتخاب کند. اسم توکن‌ها همان `TokenType` در `lexer/tokens.hpp` است. شکل BNF کامل که
ابزار روی آن کار می‌کند در `tools/ll1_check.cpp` است.

```
Program      ::= { TopDecl }
TopDecl      ::= ConstDecl
               | "void" Ident FuncRest
               | Type Ident ( FuncRest | VarRest ";" )
FuncRest     ::= "(" [ ParamList ] ")" Block
VarRest      ::= "[" IntLit "]" [ "=" ArrayInit ]      -- آرایه
               | [ "=" Expr ]                           -- اسکالر

Statement    ::= LocalDecl | NonDeclStmt
LocalDecl    ::= Type Ident VarRest ";" | ConstDecl
NonDeclStmt  ::= IfStmt | WhileStmt | ForStmt | ReturnStmt | PrintStmt
               | BreakStmt | ContinueStmt | Block | ExprOrAssign
ExprOrAssign ::= Expr [ "=" Expr ] ";"        -- Parser: اگر "=" آمد، Expr اول باید LValue باشد

Init         ::= Type Ident VarRest
               | Ident [ "[" Expr "]" ] "=" Expr
Post         ::= Ident [ "[" Expr "]" ] ( "++" | "--" | "=" Expr )

Primary      ::= IntLit | "true" | "false"
               | Ident [ "(" [ ArgList ] ")" | "[" Expr "]" ]
               | "(" Expr ")"
```

سایر قاعده‌ها (IfStmt، ForStmt، عبارت‌ها و …) مثل بخش‌های ۴ و ۵ هستند؛ بدنه‌ی if/while/for و شاخه‌ی else یک `Statement` است.

نتیجه‌ی ابزار: گرامر **اولیه** ۱۰ تعارض LL(1) (۶ علت متمایز) دارد؛ گرامر **بخش ۱۰** فقط یک تعارض دارد
(dangling else) که با قاعده‌ی «else به نزدیک‌ترین if» حل می‌شود. جزئیات در `first_follow.md`.


---
## پیوست Step 3: توکن اعشاری

```
FloatLit ::= Digit { Digit } "." Digit { Digit }
```
`FloatLit` در هیچ قاعده‌ی گرامر نیامده است. Parser آن را فقط به‌عنوان `Primary` می‌پذیرد تا Type Checker خطای معنایی بدهد (مثال `a[1.5]`). MiniC نوع float ندارد.
