#pragma once

/*******************************************************************************************************************************
 * @file   codegen.h
 *
 * @brief  Backend code generation: LLVM target initialization, optimization, object/assembly emission, and linking.
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <memory>
#include <stdexcept>
#include <string>

/* Inter-component Headers */
#include <llvm/IR/Module.h>
#include <llvm/Passes/OptimizationLevel.h>
#include <llvm/Target/TargetMachine.h>

/* Intra-component Headers */

/**
 * @defgroup YarnCompilerCodegen
 * @brief    Backend code generation library for the Yarn Compiler
 * @{
 */

class CodegenError : public std::runtime_error {
 public:
  explicit CodegenError(const std::string &msg) : std::runtime_error(msg) {}
};

/**
 * @brief  Initialize all LLVM native-target components. Must be called once before any codegen.
 */
void initializeLLVMTargets();

/**
 * @brief  Create a TargetMachine for the host platform and configure the module's data layout and triple.
 */
std::unique_ptr<llvm::TargetMachine> createTargetMachine(llvm::Module &module);

/**
 * @brief  Run the LLVM optimization pipeline on the module.
 */
void optimizeModule(llvm::Module &module, llvm::TargetMachine &TM, llvm::OptimizationLevel level);

/**
 * @brief  Emit a native object file (.o / .obj) for the module.
 * @return true on success.
 */
bool emitObjectFile(llvm::Module &module, llvm::TargetMachine &TM, const std::string &outputPath);

/**
 * @brief  Emit human-readable assembly for the module.
 * @return true on success.
 */
bool emitAssembly(llvm::Module &module, llvm::TargetMachine &TM, const std::string &outputPath);

/**
 * @brief  Link an object file (and optional runtime library) into a final executable.
 *
 *         Uses the platform's system compiler as a linker driver:
 *         - macOS / Linux / WSL: cc
 *         - Windows (MSVC):      link.exe
 *         - Windows (MinGW):     gcc
 *
 * @return true on success.
 */
bool linkExecutable(const std::string &objectPath, const std::string &outputPath,
                    const std::string &runtimePath = "");

/** @} */
