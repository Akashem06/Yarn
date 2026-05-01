/*******************************************************************************************************************************
 * @file   codegen.cc
 *
 * @brief  Backend code generation implementation: target init, optimization, object/asm emission, cross-platform linking.
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <cstdlib>
#include <sstream>

/* Inter-component Headers */
#include <llvm/Analysis/CGSCCPassManager.h>
#include <llvm/Analysis/LoopAnalysisManager.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Host.h>

/* Intra-component Headers */
#include <codegen/codegen.h>

/* ── Phase 0: Target initialization ────────────────────────────────────────────────────────────── */

void initializeLLVMTargets() {
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmPrinter();
  llvm::InitializeNativeTargetAsmParser();
}

std::unique_ptr<llvm::TargetMachine> createTargetMachine(llvm::Module &module) {
  llvm::Triple triple(llvm::sys::getDefaultTargetTriple());
  module.setTargetTriple(triple);

  std::string error;
  const llvm::Target *target = llvm::TargetRegistry::lookupTarget(triple, error);
  if (target == nullptr) {
    throw CodegenError("failed to look up target: " + error);
  }

  auto cpu = "generic";
  auto features = "";
  llvm::TargetOptions opt;
  auto targetMachine =
      std::unique_ptr<llvm::TargetMachine>(target->createTargetMachine(triple, cpu, features, opt,
                                                                       llvm::Reloc::PIC_));
  if (targetMachine == nullptr) {
    throw CodegenError("failed to create target machine");
  }

  module.setDataLayout(targetMachine->createDataLayout());
  return targetMachine;
}

/* ── Phase 1: Optimization pipeline ────────────────────────────────────────────────────────────── */

void optimizeModule(llvm::Module &module, llvm::TargetMachine &TM, llvm::OptimizationLevel level) {
  if (level == llvm::OptimizationLevel::O0) {
    return;
  }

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

/* ── Phases 2 & 6: Object and assembly emission ───────────────────────────────────────────────── */

static bool emitFile(llvm::Module &module, llvm::TargetMachine &TM, const std::string &outputPath,
                     llvm::CodeGenFileType fileType) {
  std::error_code EC;
  llvm::raw_fd_ostream dest(outputPath, EC, llvm::sys::fs::OF_None);
  if (EC) {
    llvm::errs() << "error: could not open output file '" << outputPath << "': " << EC.message() << "\n";
    return false;
  }

  llvm::legacy::PassManager pass;
  if (TM.addPassesToEmitFile(pass, dest, nullptr, fileType)) {
    llvm::errs() << "error: target machine cannot emit this file type\n";
    return false;
  }

  pass.run(module);
  dest.flush();
  return true;
}

bool emitObjectFile(llvm::Module &module, llvm::TargetMachine &TM, const std::string &outputPath) {
  return emitFile(module, TM, outputPath, llvm::CodeGenFileType::ObjectFile);
}

bool emitAssembly(llvm::Module &module, llvm::TargetMachine &TM, const std::string &outputPath) {
  return emitFile(module, TM, outputPath, llvm::CodeGenFileType::AssemblyFile);
}

/* ── Phase 3: Linking (cross-platform) ─────────────────────────────────────────────────────────── */

static std::string quoteArg(const std::string &arg) {
  return "\"" + arg + "\"";
}

bool linkExecutable(const std::string &objectPath, const std::string &outputPath,
                    const std::string &runtimePath) {
  std::ostringstream cmd;

#if defined(_WIN32) && defined(_MSC_VER)
  /* ── Windows (MSVC toolchain) ── */
  cmd << "link.exe /NOLOGO";
  cmd << " " << quoteArg(objectPath);
  if (!runtimePath.empty()) {
    cmd << " " << quoteArg(runtimePath);
  }
  cmd << " /OUT:" << quoteArg(outputPath);
  /* Link against the C runtime for printf etc. */
  cmd << " msvcrt.lib legacy_stdio_definitions.lib";

#elif defined(_WIN32)
  /* ── Windows (MinGW / GCC) ── */
  cmd << "gcc";
  cmd << " " << quoteArg(objectPath);
  if (!runtimePath.empty()) {
    cmd << " " << quoteArg(runtimePath);
  }
  cmd << " -o " << quoteArg(outputPath);

#else
  /* ── macOS / Linux / WSL ── */
  cmd << "cc";
  cmd << " " << quoteArg(objectPath);
  if (!runtimePath.empty()) {
    cmd << " " << quoteArg(runtimePath);
  }
  cmd << " -o " << quoteArg(outputPath);
#endif

  int result = std::system(cmd.str().c_str());
  if (result != 0) {
    llvm::errs() << "error: linker command failed (exit code " << result << ")\n";
    llvm::errs() << "  command: " << cmd.str() << "\n";
    return false;
  }
  return true;
}
