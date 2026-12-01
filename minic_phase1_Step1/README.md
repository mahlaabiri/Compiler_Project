# MiniC – Front End (Phase 1)

C++17 implementation of the MiniC front end, built on the Step 0 contracts.

## Quick start (Windows / MinGW)

```bat
build.bat
minic.exe tests\valid_recursion_array.mc --tokens --ast
python tests\run_tests.py minic.exe
```

## Quick start (CMake)

```sh
cmake -S . -B build
cmake --build build
./build/minic tests/valid_recursion_array.mc --tokens --ast
python tests/run_tests.py ./build/minic
```

## Source ownership

- Mahla: `lexer/`
- Regina: `parser/` and AST construction against `ast/nodes.hpp`
- Fatemeh: `semantic/type_checker.*` using `semantic/` and `errors/`

See `docs/PHASE1_IMPLEMENTATION.md` for the pipeline, preserved decisions, and known scope limits.
