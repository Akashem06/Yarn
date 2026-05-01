# Binary Generation Plan — Phase by Phase

This document is the implementation plan for taking Yarn from "prints LLVM IR text" to "produces a runnable executable."

---

## Current State

```
.yarn source -> Lexer -> Parser -> AST -> IRGenerator -> LLVM IR (text to stdout)
```

The IR is valid and verified (`llvm::verifyFunction`), but it's just printed as text. No optimization, no object file, no binary.

## Target State

```
.yarn source -> Lexer -> Parser -> AST -> IRGenerator -> Optimize -> Object File (.o) -> Link -> Executable
```

Running `yarn_compiler examples/fibonacci.yarn -o fib && ./fib` should produce a runnable binary that returns an exit code (or prints output once we have a print function).

---

## Phase 0: Foundation — Target Machine Initialization

**What:** Before LLVM can emit machine code, it needs to know what machine you're targeting.

**Where to put it:** `core/codegen/codegen.h` and `codegen.cc` (currently empty stubs).

**Steps:**

1. **Initialize LLVM targets.** Call these once at program start (in `main.cc` or a codegen init function):

```cpp
#include "llvm/Support/TargetSelect.h"

llvm::InitializeAllTargetInfos();
llvm::InitializeAllTargets();
llvm::InitializeAllTargetMCs();
llvm::InitializeAllAsmParsers();
llvm::InitializeAllAsmPrinters();
```

Alternatively, initialize only the native target (faster, smaller):
```cpp
llvm::InitializeNativeTarget();
llvm::InitializeNativeTargetAsmPrinter();
llvm::InitializeNativeTargetAsmParser();
```

2. **Get the target triple** (identifies the platform):
```cpp
auto targetTriple = llvm::sys::getDefaultTargetTriple();
module->setTargetTriple(targetTriple);
```

3. **Look up the Target** from the triple:
```cpp
std::string error;
auto target = llvm::TargetRegistry::lookupTarget(targetTriple, error);
if (!target) { /* handle error */ }
```

4. **Create the TargetMachine** (encapsulates all target-specific codegen info):
```cpp
auto CPU = "generic";
auto features = "";
llvm::TargetOptions opt;
auto targetMachine = target->createTargetMachine(
    targetTriple, CPU, features, opt, llvm::Reloc::PIC_);
```

5. **Set the data layout** on the module:
```cpp
module->setDataLayout(targetMachine->createDataLayout());
```

**LLVM headers needed:**
- `llvm/MC/TargetRegistry.h`
- `llvm/Support/TargetSelect.h`
- `llvm/Target/TargetMachine.h`
- `llvm/Target/TargetOptions.h`
- `llvm/TargetParser/Host.h`

**CMake changes:** Link additional LLVM components. Update `CMakeLists.txt`:
```cmake
llvm_map_components_to_libnames(LLVM_LIBRARIES
    core support
    # New:
    native          # native target codegen
    passes          # new pass manager
    mc              # machine code layer
)
```

Or more explicitly:
```cmake
llvm_map_components_to_libnames(LLVM_LIBRARIES
    core support
    X86CodeGen X86AsmParser X86Desc X86Info   # (or use 'native' for host arch)
    AArch64CodeGen AArch64AsmParser AArch64Desc AArch64Info  # if cross-compiling
    passes
    mc
)
```

---

## Phase 1: Optimization Pipeline

**What:** Run LLVM optimization passes on the generated IR before emitting code. This is critical — without at least `mem2reg`, the generated code will be full of unnecessary loads and stores.

**Where:** `core/codegen/codegen.cc`, called after IR generation and before object emission.

**Steps:**

1. **Set up the new pass manager:**

```cpp
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Analysis/LoopAnalysisManager.h"
#include "llvm/Analysis/CGSCCAnalysisManager.h"

void optimizeModule(llvm::Module &module, llvm::TargetMachine &TM,
                    llvm::OptimizationLevel level) {
    llvm::PassBuilder PB(&TM);

    llvm::LoopAnalysisManager LAM;
    llvm::FunctionAnalysisManager FAM;
    llvm::CGSCCAnalysisManager CGAM;
    llvm::ModuleAnalysisManager MAM;

    PB.registerModuleAnalyses(MAM);
    PB.registerCGSCCAnalyses(CGAM);
    PB.registerFunctionAnalyses(FAM);
    PB.registerLoopAnalyses(LAM);
    PB.crossRegisterProxies(LAM, FAM, CGAM, MAM);

    llvm::ModulePassManager MPM = PB.buildPerModuleDefaultPipeline(level);
    MPM.run(module, MAM);
}
```

2. **Choose optimization level based on CLI flag:**

| Flag | Level | Effect |
|------|-------|--------|
| `-O0` | `OptimizationLevel::O0` | No optimization (fast compile, debug-friendly) |
| `-O1` | `OptimizationLevel::O1` | Basic optimizations |
| `-O2` | `OptimizationLevel::O2` | Standard optimizations (good default) |
| `-O3` | `OptimizationLevel::O3` | Aggressive (may increase code size) |
| `-Os` | `OptimizationLevel::Os` | Optimize for size |

**What the default O2 pipeline includes:**
- `mem2reg` (promotes allocas to SSA registers — essential for Yarn's codegen style)
- Constant folding and propagation
- Dead code elimination
- Function inlining
- Loop optimizations (LICM, unrolling, etc.)
- Global value numbering
- CFG simplification
- And many more

---

## Phase 2: Emit Object File

**What:** Use LLVM's target machine to emit a `.o` (ELF on Linux, Mach-O on macOS, COFF on Windows) from the optimized module.

**Where:** `core/codegen/codegen.cc`

**Steps:**

```cpp
#include "llvm/IR/LegacyPassManager.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/raw_ostream.h"

bool emitObjectFile(llvm::Module &module, llvm::TargetMachine &TM,
                    const std::string &outputPath) {
    std::error_code EC;
    llvm::raw_fd_ostream dest(outputPath, EC, llvm::sys::fs::OF_None);
    if (EC) {
        llvm::errs() << "Could not open file: " << EC.message() << "\n";
        return false;
    }

    // Object file emission still uses the legacy pass manager
    llvm::legacy::PassManager pass;
    auto fileType = llvm::CodeGenFileType::ObjectFile;

    if (TM.addPassesToEmitFile(pass, dest, nullptr, fileType)) {
        llvm::errs() << "Target machine can't emit object files\n";
        return false;
    }

    pass.run(module);
    dest.flush();
    return true;
}
```

**Note:** Object file emission uses the **legacy** pass manager even if you use the new pass manager for optimization. This is intentional — LLVM's codegen pipeline hasn't fully migrated to the new PM.

**Output:** A `.o` file containing machine code, symbols, and relocation entries for the target platform.

---

## Phase 3: Linking — Producing the Executable

**What:** Take the `.o` file and link it with the C runtime to produce a runnable executable.

**Why the C runtime?** Your `main` function needs the C runtime startup code (`crt0`/`crt1`) to set up the stack, call `main`, and handle the return value as an exit code. Without it, the OS doesn't know how to run your code.

**Approach: Invoke the system compiler as a linker driver.**

This is what every LLVM-based compiler does (including Clang and Rust). You shell out to `cc` (or `clang`, or `gcc`) and let it handle the platform-specific linking details.

```cpp
#include <cstdlib>

bool linkObjectFile(const std::string &objectPath,
                    const std::string &outputPath) {
    std::string cmd = "cc " + objectPath + " -o " + outputPath;
    int result = std::system(cmd.c_str());
    return result == 0;
}
```

**Why not link directly?**
- Linking is platform-specific and fiendishly complex (different on macOS, Linux, Windows)
- The system compiler knows where `crt0.o`, `libc.so`/`libc.dylib`, and startup objects live
- You'd need to replicate all of that knowledge, including SDK paths, sysroot, dynamic linker paths
- Even Clang, which has `lld` built in, still needs to compute all the platform-specific linker flags

**Alternative: Use `lld` directly.** LLVM includes `lld`, a fast cross-platform linker. You can link it as a library:
```cpp
#include "lld/Common/Driver.h"
lld::elf::link(args, ...);  // or lld::macho::link() on macOS
```
This avoids shelling out but requires linking against lld libraries and computing the right arguments yourself. Not worth it for now.

---

## Phase 4: Update the Driver

**What:** Rewrite `main.cc` to orchestrate the full pipeline with proper CLI flags.

**CLI interface:**

```
yarn_compiler <input.yarn> [options]

Options:
  -o <file>     Output file (default: a.out)
  -O<level>     Optimization level: 0, 1, 2, 3, s (default: 0)
  --emit-ir     Print LLVM IR to stdout (current behavior)
  --emit-obj    Emit object file only (don't link)
  -c            Same as --emit-obj
  --emit-asm    Emit assembly text
  -S            Same as --emit-asm
```

**Updated pipeline in pseudocode:**

```
main(argc, argv):
    // 1. Parse CLI arguments
    args = parseArgs(argc, argv)

    // 2. Initialize LLVM targets
    initializeLLVMTargets()

    // 3. Frontend
    source = readFile(args.inputFile)
    tokens = Lexer(source).tokenize()
    ast = Parser(tokens).parse()

    // 4. IR generation
    irgen = IRGenerator(args.inputFile)
    module = irgen.generate(ast)

    // 5. Set up target machine
    targetMachine = createTargetMachine()
    module.setDataLayout(targetMachine.dataLayout)
    module.setTargetTriple(targetMachine.triple)

    // 6. Handle --emit-ir
    if args.emitIR:
        module.print(stdout)
        return 0

    // 7. Optimize
    optimizeModule(module, targetMachine, args.optLevel)

    // 8. Handle --emit-asm
    if args.emitAsm:
        emitAssembly(module, targetMachine, args.outputFile)
        return 0

    // 9. Emit object file
    objPath = args.emitObj ? args.outputFile : tempfile(".o")
    emitObjectFile(module, targetMachine, objPath)

    // 10. Handle --emit-obj / -c
    if args.emitObj:
        return 0

    // 11. Link
    linkObjectFile(objPath, args.outputFile)
    removeTempFile(objPath)
    return 0
```

---

## Phase 5: Runtime Support (Minimal Standard Library)

**What:** Without at least a `print` function, you can only observe your program's behavior through its exit code. You need a way to call C functions.

**Approach 1: Extern declarations (minimal)**

Declare C functions as `extern` in LLVM IR so Yarn programs can call them. The linker resolves them from libc.

In the IR generator, before processing user code:
```cpp
// Declare printf
auto printfType = llvm::FunctionType::get(
    builder->getInt32Ty(),                    // returns int
    {llvm::PointerType::getUnqual(*context)}, // char* format string
    true                                       // variadic
);
llvm::Function::Create(printfType, llvm::Function::ExternalLinkage, "printf", module.get());
```

Then Yarn code can call `printf` directly (once you handle string literals and variadic calls).

**Approach 2: Yarn runtime library (better)**

Write a small C file (`runtime.c`) with wrapper functions:

```c
// runtime/runtime.c
#include <stdio.h>

void print_i32(int x)    { printf("%d\n", x); }
void print_f64(double x) { printf("%f\n", x); }
void print_bool(int x)   { printf("%s\n", x ? "true" : "false"); }
```

Compile it to `runtime.o` and link it alongside the user's code:
```
cc user.o runtime.o -o program
```

Declare the runtime functions in the IR generator:
```cpp
// Declare print_i32(i32) -> void
auto printI32Type = llvm::FunctionType::get(
    builder->getVoidTy(), {builder->getInt32Ty()}, false);
llvm::Function::Create(printI32Type, llvm::Function::ExternalLinkage,
                        "print_i32", module.get());
```

Then in Yarn, `print(x)` where `x: i32` maps to a call to `print_i32`.

**Approach 2 is recommended.** It gives you a clean boundary between Yarn's type-safe world and C's unsafe world. You can add more runtime functions over time (memory allocation, string operations, etc.) without changing the compiler's IR generation.

---

## Phase 6: Assembly Output (Bonus)

**What:** Emit human-readable assembly instead of (or in addition to) object code.

```cpp
bool emitAssembly(llvm::Module &module, llvm::TargetMachine &TM,
                  const std::string &outputPath) {
    std::error_code EC;
    llvm::raw_fd_ostream dest(outputPath, EC, llvm::sys::fs::OF_None);
    if (EC) return false;

    llvm::legacy::PassManager pass;
    auto fileType = llvm::CodeGenFileType::AssemblyFile;  // <-- only difference

    if (TM.addPassesToEmitFile(pass, dest, nullptr, fileType))
        return false;

    pass.run(module);
    dest.flush();
    return true;
}
```

Useful for debugging codegen and understanding what instructions LLVM chose.

---

## Implementation Order

| Step | Phase | What to do | Files to modify/create |
|------|-------|-----------|----------------------|
| 1 | 0 | LLVM target initialization | `codegen.h`, `codegen.cc`, `CMakeLists.txt` |
| 2 | 0 | Create TargetMachine, set data layout | `codegen.h`, `codegen.cc` |
| 3 | 2 | Object file emission function | `codegen.cc` |
| 4 | 3 | Linker invocation function | `codegen.cc` |
| 5 | 4 | CLI argument parsing | `main.cc` |
| 6 | 4 | Wire up full pipeline in main | `main.cc` |
| 7 | — | **Milestone: can compile and run hello_world.yarn** | Test it! |
| 8 | 1 | Add optimization pipeline | `codegen.cc` |
| 9 | 4 | Add `-O` flag support | `main.cc` |
| 10 | 5 | Create `runtime.c` with print functions | `runtime/runtime.c` |
| 11 | 5 | Declare runtime functions in IR gen | `irgen.cc` |
| 12 | 5 | Link runtime into final binary | `codegen.cc`, `main.cc` |
| 13 | — | **Milestone: fibonacci.yarn prints output** | Test it! |
| 14 | 6 | Assembly emission | `codegen.cc` |
| 15 | 4 | Add `--emit-asm` / `-S` flag | `main.cc` |
| 16 | — | **Milestone: full CLI feature set** | Test it! |

---

## What the End Result Looks Like

```bash
# Compile and run fibonacci
$ ./yarn_compiler examples/fibonacci.yarn -o fib
$ ./fib
$ echo $?
55

# With optimization
$ ./yarn_compiler examples/fibonacci.yarn -O2 -o fib_fast

# Emit IR (current behavior, preserved)
$ ./yarn_compiler examples/fibonacci.yarn --emit-ir

# Emit assembly
$ ./yarn_compiler examples/fibonacci.yarn -S -o fib.s

# Emit object only
$ ./yarn_compiler examples/fibonacci.yarn -c -o fib.o

# Once runtime/print is added:
$ cat examples/print_demo.yarn
func<i32> main() {
    x: i32 = 42;
    print(x);
    return 0;
}
$ ./yarn_compiler examples/print_demo.yarn -o demo
$ ./demo
42
```

---

## CMakeLists.txt Changes Summary

The top-level `CMakeLists.txt` needs these updates:

```cmake
# Find LLVM with additional components
llvm_map_components_to_libnames(LLVM_LIBRARIES
    core
    support
    native            # adds host target codegen + asm printer
    passes            # new pass manager
    mc                # machine code emission
)

# Add runtime directory (if using runtime.c approach)
add_subdirectory(runtime)
```

The `core/codegen/CMakeLists.txt` needs LLVM include dirs and link targets.

---

## Risks and Gotchas

1. **LLVM version differences.** The pass manager API changed between LLVM 14-18. Pin your minimum version in CMake and test against it.

2. **macOS specifics.** Apple's linker (`ld64`) needs `-lSystem` instead of `-lc`. Using `cc` as the linker driver handles this automatically.

3. **Windows.** Object format is COFF, not ELF. Linker is `link.exe` or `lld-link`. The `system("cc ...")` approach won't work — you'd need `system("cl ...")` or `system("link ...")`. Cross that bridge later; focus on Unix first.

4. **Position-independent code.** Use `llvm::Reloc::PIC_` when creating the target machine. Required on macOS, good practice everywhere.

5. **Temp file cleanup.** The `.o` file created during compilation should be cleaned up after linking. Use RAII or a scope guard.

6. **Large LLVM link times.** Linking against LLVM libraries is slow. Consider using `LLVM_LINK_LLVM_DYLIB` (shared libLLVM) during development.
