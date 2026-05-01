/*******************************************************************************************************************************
 * @file   main.cc
 *
 * @brief  Yarn compiler driver — reads a .yarn source file, lexes, parses, generates IR, optimizes, and emits a binary.
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <cstdio>
#include <iostream>
#include <string>

/* Inter-component Headers */
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>

/* Intra-component Headers */
#include <codegen/codegen.h>
#include <ir/irgen.h>
#include <lexer/lexer.h>
#include <parser/parser.h>
#include <utils/file_io.h>

/* ── CLI argument parsing ──────────────────────────────────────────────────────────────────────── */

enum class EmitMode { Executable, IR, ObjectFile, Assembly };

struct CompilerArgs {
  std::string inputFile;
  std::string outputFile;
  llvm::OptimizationLevel optLevel = llvm::OptimizationLevel::O0;
  EmitMode emitMode = EmitMode::Executable;
};

static void printUsage(const char *progName) {
  std::cerr << "usage: " << progName << " <input.yarn> [options]\n"
            << "\n"
            << "options:\n"
            << "  -o <file>     Output file (default: a.out / a.exe)\n"
            << "  -O<level>     Optimization level: 0, 1, 2, 3, s (default: 0)\n"
            << "  --emit-ir     Print LLVM IR to stdout\n"
            << "  --emit-obj    Emit object file only (don't link)\n"
            << "  -c            Same as --emit-obj\n"
            << "  --emit-asm    Emit assembly text\n"
            << "  -S            Same as --emit-asm\n";
}

static bool parseArgs(int argc, char *argv[], CompilerArgs &args) {
  if (argc < 2) {
    printUsage(argv[0]);
    return false;
  }

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];

    if (arg == "-o") {
      if (i + 1 >= argc) {
        std::cerr << "error: -o requires an argument\n";
        return false;
      }
      args.outputFile = argv[++i];
    } else if (arg == "-O0") {
      args.optLevel = llvm::OptimizationLevel::O0;
    } else if (arg == "-O1") {
      args.optLevel = llvm::OptimizationLevel::O1;
    } else if (arg == "-O2") {
      args.optLevel = llvm::OptimizationLevel::O2;
    } else if (arg == "-O3") {
      args.optLevel = llvm::OptimizationLevel::O3;
    } else if (arg == "-Os") {
      args.optLevel = llvm::OptimizationLevel::Os;
    } else if (arg == "--emit-ir") {
      args.emitMode = EmitMode::IR;
    } else if (arg == "--emit-obj" || arg == "-c") {
      args.emitMode = EmitMode::ObjectFile;
    } else if (arg == "--emit-asm" || arg == "-S") {
      args.emitMode = EmitMode::Assembly;
    } else if (arg[0] == '-') {
      std::cerr << "error: unknown option '" << arg << "'\n";
      printUsage(argv[0]);
      return false;
    } else {
      if (!args.inputFile.empty()) {
        std::cerr << "error: multiple input files are not supported\n";
        return false;
      }
      args.inputFile = arg;
    }
  }

  if (args.inputFile.empty()) {
    std::cerr << "error: no input file\n";
    printUsage(argv[0]);
    return false;
  }

  return true;
}

/* ── Default output file names ─────────────────────────────────────────────────────────────────── */

static std::string defaultOutputFile(EmitMode mode, const std::string &inputFile) {
  /* Strip directory and extension from input to get a base name. */
  auto slash = inputFile.find_last_of("/\\");
  std::string base = (slash == std::string::npos) ? inputFile : inputFile.substr(slash + 1);
  auto dot = base.rfind('.');
  if (dot != std::string::npos) {
    base = base.substr(0, dot);
  }

  switch (mode) {
    case EmitMode::ObjectFile: return base + ".o";
    case EmitMode::Assembly:   return base + ".s";
    case EmitMode::Executable:
#ifdef _WIN32
      return base + ".exe";
#else
      return "a.out";
#endif
    case EmitMode::IR: return "";  /* stdout */
  }
  return "a.out";
}

/* ── main ──────────────────────────────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[]) {
  /* 1. Parse CLI arguments. */
  CompilerArgs args;
  if (!parseArgs(argc, argv, args)) {
    return 1;
  }

  /* 2. Initialize LLVM targets. */
  initializeLLVMTargets();

  /* 3. Frontend: read → lex → parse. */
  std::string source;
  try {
    source = yarn::readFile(args.inputFile);
  } catch (const std::runtime_error &e) {
    std::cerr << "error: " << e.what() << std::endl;
    return 1;
  }

  Lexer lexer(source);
  Parser parser(lexer);

  std::unique_ptr<ProgramNode> program;
  try {
    program = parser.parseProgram();
  } catch (const ParseError &e) {
    std::cerr << args.inputFile << ":" << e.line << ":" << e.col << ": parse error: " << e.what()
              << std::endl;
    return 1;
  }

  /* 4. IR generation. */
  IRGenerator irgen(args.inputFile);
  try {
    irgen.generate(*program);
  } catch (const IRGenError &e) {
    std::cerr << "ir error: " << e.what() << std::endl;
    return 1;
  }

  /* 5. Set up target machine. */
  std::unique_ptr<llvm::TargetMachine> TM;
  try {
    TM = createTargetMachine(irgen.getModule());
  } catch (const CodegenError &e) {
    std::cerr << "codegen error: " << e.what() << std::endl;
    return 1;
  }

  /* 6. Handle --emit-ir (print IR and exit). */
  if (args.emitMode == EmitMode::IR) {
    /* Optionally optimize before printing IR. */
    optimizeModule(irgen.getModule(), *TM, args.optLevel);
    irgen.getModule().print(llvm::outs(), nullptr);
    return 0;
  }

  /* 7. Optimize. */
  optimizeModule(irgen.getModule(), *TM, args.optLevel);

  /* 8. Determine output file. */
  std::string outputFile =
      args.outputFile.empty() ? defaultOutputFile(args.emitMode, args.inputFile) : args.outputFile;

  /* 9. Handle --emit-asm / -S. */
  if (args.emitMode == EmitMode::Assembly) {
    if (!emitAssembly(irgen.getModule(), *TM, outputFile)) {
      return 1;
    }
    return 0;
  }

  /* 10. Emit object file. */
  std::string objPath;
  bool isTempObj = (args.emitMode == EmitMode::Executable);

  if (isTempObj) {
    /* Create a temporary .o file that will be cleaned up after linking. */
    llvm::SmallString<128> tempPath;
    std::error_code EC = llvm::sys::fs::createTemporaryFile("yarn", "o", tempPath);
    if (EC) {
      std::cerr << "error: could not create temp file: " << EC.message() << std::endl;
      return 1;
    }
    objPath = std::string(tempPath);
  } else {
    objPath = outputFile;
  }

  if (!emitObjectFile(irgen.getModule(), *TM, objPath)) {
    return 1;
  }

  /* 11. Handle --emit-obj / -c (stop after emitting object). */
  if (args.emitMode == EmitMode::ObjectFile) {
    return 0;
  }

  /* 12. Link into executable. */
  std::string runtimeLib;
#ifdef YARN_RUNTIME_LIB
  runtimeLib = YARN_RUNTIME_LIB;
#endif

  bool linked = linkExecutable(objPath, outputFile, runtimeLib);

  /* 13. Clean up temp object file. */
  if (isTempObj) {
    llvm::sys::fs::remove(objPath);
  }

  return linked ? 0 : 1;
}
