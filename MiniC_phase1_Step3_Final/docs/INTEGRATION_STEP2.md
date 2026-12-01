# Step 2 — Integration (C++17)

## 1. Final pipeline

The integrated executable runs the front end in this order:

1. Read the `.mc` source file.
2. Run `Lexer::tokenize()` and receive `std::vector<Token>`.
3. Pass that token stream to `Parser`.
4. Build one `ast::Program`.
5. If no lexical or syntax errors exist, run `TypeChecker::check()` on the AST.
6. Keep the `TypeChecker` alive while the annotated AST is printed or consumed.
7. Print collected diagnostics and return a meaningful process exit code.

The pipeline is implemented in `main.cpp`.

## 2. Frozen module contracts

| Boundary | Contract |
|---|---|
| Lexer → Parser | `std::vector<Token>`; token kinds use `TokenType`; each token carries lexeme, line, and column |
| Parser → Semantic | `std::unique_ptr<ast::Program>`; nodes are declared in `ast/nodes.hpp` |
| Semantic → AST | Expression `type` fields are filled; declarations and references receive stable optional `SymbolId` values |
| Semantic → diagnostics | Errors are added to the shared `ErrorReporter` |

No module uses a second incompatible representation of tokens or AST nodes.

## 3. Error policy

- Lexical errors are collected by `ErrorReporter`; parsing is skipped for a damaged token stream to avoid misleading syntax cascades.
- Syntax errors are collected by the Parser's recovery logic.
- Semantic analysis is skipped if lexical or syntax errors exist because the AST may be incomplete.
- Semantic errors do not stop traversal; the checker continues where safe and reports multiple diagnostics.
- Exit code `0`: successful compilation.
- Exit code `1`: source errors.
- Exit code `2`: command-line or input-file failure.

## 4. Annotated AST lifetime

AST nodes store `SymbolId`, not raw pointers into scope maps. The `SymbolTable` retains a stable symbol archive. Because that archive belongs to `TypeChecker`, the checker must outlive any use of symbol IDs in the AST. `main.cpp` therefore owns the checker through AST printing.

## 5. Integration-specific correction

The integration review found that a function identifier could be treated like an ordinary variable, for example:

```c
int getValue() { return 7; }
int main() {
    getValue = 3;  // semantic error
    return 0;
}
```

`TypeChecker` now rejects a function name used as a variable. A call such as `getValue()` remains valid.

## 6. Validation

- Compile all production translation units together using `g++ -std=c++17 -Wall -Wextra -pedantic`.
- Compile and execute independent Lexer, Parser, and Semantic unit tests.
- Run the C++ end-to-end runner directly or through CTest (`ctest --test-dir build --output-on-failure`).
- Execute end-to-end sample programs.
- Verify valid programs return `0`, source errors return `1`, and usage/input failures return `2`.

The integration tests are under `tests/`. The C++ integration runner is `tests/run_integration_tests.cpp`; the Windows convenience script is `tests/run_integration_tests.bat`.
