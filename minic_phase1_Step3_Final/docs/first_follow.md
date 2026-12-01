# FIRST / FOLLOW و بررسی LL(1) برای MiniC

خروجی `tools/ll1_check.cpp (g++ -std=c++17 tools/ll1_check.cpp -o ll1_check && ll1_check ll1)` (برای گرامر اولیه: `original`، برای گرامر بخش ۱۰ `grammar.md`: `ll1`). ε یعنی رشته‌ی تهی و `$` پایان ورودی (`EOF_TOKEN`). اسم‌ها همان `TokenType` در `lexer/tokens.hpp` است.

## ۱. نتیجه‌ی کوتاه

- گرامر اولیه‌ی `grammar.md`: **۱۰ تعارض LL(1)** که به ۶ علت برمی‌گردد (جدول زیر).
- گرامر فاکتورگیری‌شده (بخش ۱۰ از `grammar.md`): **۱ تعارض**، همان dangling else که با «else به نزدیک‌ترین if» حل می‌شود.
- بنابراین Parser بازگشتی نزولی با یک توکن lookahead کافی است و نیازی به backtracking نیست.

## ۲. تعارض‌های گرامر اولیه و راه‌حل

| # | غیرپایانه | دو شاخه‌ی متعارض | توکن مشترک | راه‌حل |
|---|---|---|---|---|
| 1 | Item (Program) | GlobalDecl در برابر FunctionDecl | KW_INT، KW_BOOL | فاکتور: `Type Ident` سپس `(` یا `[`/`=`/`;` |
| 2 | VarDeclCore | ScalarVarDecl در برابر ArrayVarDecl | KW_INT، KW_BOOL | فاکتور: بعد از `Type Ident` اگر `[` بود آرایه (`VarRest`) |
| 3 | Statement | AssignStmt در برابر ExprStmt | IDENT | `ExprOrAssign ::= Expr [ "=" Expr ] ";"` و بررسی LValue در Parser |
| 4 | OptElse (IfStmt) | `else Statement` در برابر ε | KW_ELSE | ذاتی (dangling else): انتخاب حریصانه؛ else به نزدیک‌ترین if |
| 5 | Post | سه شاخه‌ی `LValue ++`، `LValue --`، `LValue = Expr` | IDENT | فاکتور: `LValue ( ++ \| -- \| = Expr )` |
| 6 | Primary | `Ident` در برابر `Ident(...)` در برابر `Ident[...]` | IDENT | فاکتور: `Ident [ ( ... ) \| [ ... ] ]` |

خروجی خام ابزار برای گرامر اولیه (هر ردیف = یک جفت شاخه):

```
LL(1) CONFLICTS: 10
  [Item]  'GlobalDecl'  vs  'FunctionDecl'  on  ['KW_BOOL', 'KW_INT']
  [VarDeclCore]  'ScalarVarDecl'  vs  'ArrayVarDecl'  on  ['KW_BOOL', 'KW_INT']
  [Statement]  'AssignStmt'  vs  'ExprStmt'  on  ['IDENT']
  [OptElse]  'KW_ELSE Statement'  vs  'ε'  on  ['KW_ELSE']
  [Post]  'LValue INCREMENT'  vs  'LValue DECREMENT'  on  ['IDENT']
  [Post]  'LValue INCREMENT'  vs  'LValue ASSIGN Expr'  on  ['IDENT']
  [Post]  'LValue DECREMENT'  vs  'LValue ASSIGN Expr'  on  ['IDENT']
  [Primary]  'IDENT'  vs  'IDENT LPAREN OptArgs RPAREN'  on  ['IDENT']
  [Primary]  'IDENT'  vs  'IDENT LBRACK Expr RBRACK'  on  ['IDENT']
  [Primary]  'IDENT LPAREN OptArgs RPAREN'  vs  'IDENT LBRACK Expr RBRACK'  on  ['IDENT']
```


## ۴. جدول FIRST و FOLLOW (گرامر بخش ۱۰)

غیرپایانه‌های کمکی (`...Tail`، `Opt...`، `...Rest`) از بسط EBNF (`{ }` و `[ ]`) و فاکتورگیری آمده‌اند.

| غیرپایانه | FIRST | FOLLOW |
|---|---|---|
| `Program` | { KW_BOOL, KW_FINAL, KW_INT, KW_VOID, ε } | { $ } |
| `TopList` | { KW_BOOL, KW_FINAL, KW_INT, KW_VOID, ε } | { $ } |
| `TopDecl` | { KW_BOOL, KW_FINAL, KW_INT, KW_VOID } | { $, KW_BOOL, KW_FINAL, KW_INT, KW_VOID } |
| `TopRest` | { ASSIGN, LBRACK, LPAREN, SEMICOLON } | { $, KW_BOOL, KW_FINAL, KW_INT, KW_VOID } |
| `FuncRest` | { LPAREN } | { $, KW_BOOL, KW_FINAL, KW_INT, KW_VOID } |
| `Type` | { KW_BOOL, KW_INT } | { IDENT } |
| `VarRest` | { ASSIGN, LBRACK, ε } | { SEMICOLON } |
| `OptArrInit` | { ASSIGN, ε } | { SEMICOLON } |
| `OptInit` | { ASSIGN, ε } | { SEMICOLON } |
| `ConstDecl` | { KW_FINAL } | { $, IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_VOID, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `ArrayInit` | { LBRACE } | { SEMICOLON } |
| `OptElems` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS, ε } | { RBRACE } |
| `ElemTail` | { COMMA, ε } | { RBRACE } |
| `OptParams` | { KW_BOOL, KW_INT, ε } | { RPAREN } |
| `ParamList` | { KW_BOOL, KW_INT } | { RPAREN } |
| `ParamTail` | { COMMA, ε } | { RPAREN } |
| `Param` | { KW_BOOL, KW_INT } | { COMMA, RPAREN } |
| `Block` | { LBRACE } | { $, IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_VOID, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `StmtList` | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, ε } | { RBRACE } |
| `Statement` | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `LocalDecl` | { KW_BOOL, KW_FINAL, KW_INT } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `NonDeclStmt` | { IDENT, INT_LIT, KW_BREAK, KW_CONTINUE, KW_FALSE, KW_FOR, KW_IF, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `ExprOrAssign` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `AssignTail` | { ASSIGN, ε } | { SEMICOLON } |
| `IfStmt` | { KW_IF } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `ElsePart` | { KW_ELSE, ε } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `WhileStmt` | { KW_WHILE } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `ForStmt` | { KW_FOR } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `OptInitF` | { IDENT, KW_BOOL, KW_INT, ε } | { SEMICOLON } |
| `Init` | { IDENT, KW_BOOL, KW_INT } | { SEMICOLON } |
| `LTail` | { LBRACK, ε } | { ASSIGN, DECREMENT, INCREMENT } |
| `OptExpr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS, ε } | { SEMICOLON } |
| `OptPost` | { IDENT, ε } | { RPAREN } |
| `Post` | { IDENT } | { RPAREN } |
| `PostRest` | { ASSIGN, DECREMENT, INCREMENT } | { RPAREN } |
| `ReturnStmt` | { KW_RETURN } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `PrintStmt` | { KW_PRINT } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `BreakStmt` | { KW_BREAK } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `ContinueStmt` | { KW_CONTINUE } | { IDENT, INT_LIT, KW_BOOL, KW_BREAK, KW_CONTINUE, KW_ELSE, KW_FALSE, KW_FINAL, KW_FOR, KW_IF, KW_INT, KW_NOT, KW_PRINT, KW_RETURN, KW_TRUE, KW_WHILE, LBRACE, LPAREN, MINUS, RBRACE } |
| `Expr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { ASSIGN, COMMA, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `OrExpr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { ASSIGN, COMMA, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `OrTail` | { KW_OR, ε } | { ASSIGN, COMMA, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `AndExpr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { ASSIGN, COMMA, KW_OR, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `AndTail` | { KW_AND, ε } | { ASSIGN, COMMA, KW_OR, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `EqExpr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { ASSIGN, COMMA, KW_AND, KW_OR, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `EqTail` | { EQ, NEQ, ε } | { ASSIGN, COMMA, KW_AND, KW_OR, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `RelExpr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { ASSIGN, COMMA, EQ, KW_AND, KW_OR, NEQ, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `RelTail` | { GT, GTE, LT, LTE, ε } | { ASSIGN, COMMA, EQ, KW_AND, KW_OR, NEQ, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `AddExpr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { ASSIGN, COMMA, EQ, GT, GTE, KW_AND, KW_OR, LT, LTE, NEQ, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `AddTail` | { MINUS, PLUS, ε } | { ASSIGN, COMMA, EQ, GT, GTE, KW_AND, KW_OR, LT, LTE, NEQ, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `MulExpr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { ASSIGN, COMMA, EQ, GT, GTE, KW_AND, KW_OR, LT, LTE, MINUS, NEQ, PLUS, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `MulTail` | { DIV, MOD, MUL, ε } | { ASSIGN, COMMA, EQ, GT, GTE, KW_AND, KW_OR, LT, LTE, MINUS, NEQ, PLUS, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `UnaryExpr` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { ASSIGN, COMMA, DIV, EQ, GT, GTE, KW_AND, KW_OR, LT, LTE, MINUS, MOD, MUL, NEQ, PLUS, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `PostfixExpr` | { IDENT, INT_LIT, KW_FALSE, KW_TRUE, LPAREN } | { ASSIGN, COMMA, DIV, EQ, GT, GTE, KW_AND, KW_OR, LT, LTE, MINUS, MOD, MUL, NEQ, PLUS, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `PostTail` | { DECREMENT, INCREMENT, ε } | { ASSIGN, COMMA, DIV, EQ, GT, GTE, KW_AND, KW_OR, LT, LTE, MINUS, MOD, MUL, NEQ, PLUS, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `Primary` | { IDENT, INT_LIT, KW_FALSE, KW_TRUE, LPAREN } | { ASSIGN, COMMA, DECREMENT, DIV, EQ, GT, GTE, INCREMENT, KW_AND, KW_OR, LT, LTE, MINUS, MOD, MUL, NEQ, PLUS, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `PrimaryTail` | { LBRACK, LPAREN, ε } | { ASSIGN, COMMA, DECREMENT, DIV, EQ, GT, GTE, INCREMENT, KW_AND, KW_OR, LT, LTE, MINUS, MOD, MUL, NEQ, PLUS, RBRACE, RBRACK, RPAREN, SEMICOLON } |
| `OptArgs` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS, ε } | { RPAREN } |
| `ArgList` | { IDENT, INT_LIT, KW_FALSE, KW_NOT, KW_TRUE, LPAREN, MINUS } | { RPAREN } |
| `ArgTail` | { COMMA, ε } | { RPAREN } |

## ۵. شاخه‌های تصمیم مهم Parser (جدول تجزیه‌ی فشرده)

| غیرپایانه | توکن بعدی | شاخه |
|---|---|---|
| TopDecl | KW_FINAL | ConstDecl |
| TopDecl | KW_VOID | `void Ident FuncRest` |
| TopDecl | KW_INT، KW_BOOL | `Type Ident TopRest` |
| TopRest | LPAREN | FuncRest (تابع) |
| TopRest | LBRACK، ASSIGN، SEMICOLON | VarRest `;` (متغیر سراسری) |
| VarRest | LBRACK | آرایه: `[ IntLit ] [ = ArrayInit ]` |
| VarRest | ASSIGN، SEMICOLON | اسکالر: `[ = Expr ]` |
| Statement | KW_INT، KW_BOOL، KW_FINAL | LocalDecl |
| Statement | KW_IF / KW_WHILE / KW_FOR / KW_RETURN / KW_PRINT / KW_BREAK / KW_CONTINUE / LBRACE | شاخه‌ی هم‌نام در NonDeclStmt |
| Statement | IDENT، INT_LIT، KW_TRUE، KW_FALSE، LPAREN، KW_NOT، MINUS | ExprOrAssign |
| AssignTail | ASSIGN | `= Expr` |
| AssignTail | SEMICOLON | ε |
| ElsePart | KW_ELSE | `else Statement` (حریصانه) |
| ElsePart | FOLLOW(IfStmt) | ε |
| OptInitF (for) | KW_INT، KW_BOOL / IDENT / SEMICOLON | Init اسکالر / Init انتسابی / ε |
| PostRest | INCREMENT / DECREMENT / ASSIGN | `++` / `--` / `= Expr` |
| UnaryExpr | KW_NOT / MINUS / بقیه‌ی FIRST(Expr) | `not` / `-` / PostfixExpr |
| Primary | IDENT | `Ident PrimaryTail` |
| PrimaryTail | LPAREN / LBRACK / غیر آن | فراخوانی / اندیس / متغیر ساده (ε) |

هر جدول سطح عملگر (`OrTail`، `AndTail`، `EqTail`، `RelTail`، `AddTail`، `MulTail`): اگر توکن بعدی عملگر همان سطح بود، حلقه ادامه دارد (چپ‌شرکت‌پذیر)، وگرنه ε.
