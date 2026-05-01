# Yarn

A custom programming language compiler with a hand-written frontend (lexer, parser, AST) and LLVM-powered backend, following the Kaleidoscope tutorial's general approach.

## Prerequisites

- CMake 3.15+
- C++17 compiler
- LLVM (install via `brew install llvm` on macOS)
- Google Test (install via `brew install googletest` for unit tests)

## Building

```bash
cmake -S . -B build -DLLVM_DIR=$(brew --prefix llvm)/lib/cmake/llvm
cmake --build build
```

## Usage

```bash
./build/yarn_compiler <file.yarn>
```

This reads a `.yarn` source file, parses it, and prints LLVM IR to stdout.

```bash
./build/yarn_compiler examples/fibonacci.yarn
```

## Language Overview

```yarn
func<i32> fib(n: i32) {
    a: i32 = 0;
    b: i32 = 1;
    i: i32 = 0;
    while (i < n) {
        t: i32 = a + b;
        a = b;
        b = t;
        i = i + 1;
    }
    return a;
}

func<i32> main() {
    return fib(10);
}
```

- **Types:** `i32`, `f64`, `bool`
- **Functions:** `func<ReturnType> name(param: type) { ... }`
- **Variables:** `name: type = expr;`
- **Control flow:** `if`/`else`, `while`
- **Operators:** `+`, `-`, `*`, `/`, `<`, `<=`, `>`, `>=`, `==`, `!=`

See `docs/LANGUAGE.md` for the full language specification.

## Tests

```bash
cmake --build build --target unit_test
```

## Formatting

```bash
cmake --build build --target format
```
