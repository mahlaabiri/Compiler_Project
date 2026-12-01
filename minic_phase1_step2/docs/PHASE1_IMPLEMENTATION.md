# MiniC – Phase 1 implementation (C++17)

## Team ownership

- **Mahla – Lexer:** `lexer/lexer.hpp`, `lexer/lexer.cpp`, using the frozen `Token` contract in `lexer/tokens.hpp`.
- **Regina – Parser and AST construction:** `parser/parser.hpp`, `parser/parser.cpp`; AST node definitions and printer remain in `ast/` from Step 0.
- **Fatemeh – Semantic analysis:** `semantic/type_checker.hpp`, `semantic/type_checker.cpp`; uses the Step 0 `SymbolTable`, `SymbolId`, `Type`, and `ErrorReporter`.
- **Integration:** `main.cpp`, `CMakeLists.txt`, `build.bat`.

## Pipeline

`source file -> Lexer -> vector<Token> -> Parser -> Program AST -> TypeChecker -> annotated AST`

The semantic pass is skipped when lexical or syntax errors exist. All diagnostics are collected by `ErrorReporter` and printed in the frozen format. `TypeChecker` is kept alive through output because it owns the persistent `SymbolTable` archive referenced by `SymbolId` values in the AST; downstream Phase 2 code can use `checker.symbols().byId(id)` while the checker remains alive.

## Build

Windows MinGW:

```bat
build.bat
minic.exe tests\valid_recursion_array.mc --tokens --ast
```

CMake:

```sh
cmake -S . -B build
cmake --build build
./build/minic tests/valid_basic.mc --ast
```

## Tests

Independent module tests (matching the Step 1 parallel work plan):

```sh
python tests/run_unit_tests.py
```

End-to-end tests after building:

```sh
python tests/run_tests.py ./minic
```

The independent tests exercise Lexer output, Parser behavior with a manually constructed token list, and Semantic behavior with a manually constructed AST. The end-to-end suite covers valid declarations and expressions, recursion, arrays, loops, break/continue, lexical errors, syntax errors, and semantic errors.

## Frozen design decisions retained

- `and/or/not` are the official logical spellings; `&&/||/!` are lexical aliases.
- `++/--` are postfix only.
- assignment is a statement, not an expression.
- array initializers use braces; arrays are one-dimensional `int` or `bool` arrays.
- `final` values cannot be assigned again.
- nested scopes support shadowing; same-scope redefinition is rejected.
- function signatures are registered before checking function bodies, enabling forward calls and recursion.
- parameters and the outermost function body share one scope.
- non-void functions must structurally return on every path according to the Step 0 decision.
- parser uses panic-style synchronization at statement/declaration boundaries.

## Current limitations / integration review

This is the Phase 1 front end only. It does not generate intermediate code, optimize code, or perform control-flow analysis. The return-path rule is the agreed structural approximation, not a full control-flow proof. Before final submission, the team should run the instructor's hidden tests and review edge cases together.
