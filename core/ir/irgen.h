#pragma once

/*******************************************************************************************************************************
 * @file   irgen.h
 *
 * @brief  LLVM IR generation for the Yarn MVP language.
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

/* Inter-component Headers */
#include <common/common.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Value.h>

/* Intra-component Headers */
#include <ast/ast.h>

/**
 * @defgroup YarnCompilerIR
 * @brief    LLVM IR generation library for the Yarn Compiler
 * @{
 */

class IRGenError : public std::runtime_error {
 public:
  explicit IRGenError(const std::string &msg) : std::runtime_error(msg) {}
};

class IRGenerator {
 public:
  IRGenerator(const std::string &moduleName);

  /**
   * @brief   Emit LLVM IR for the given program.
   */
  void generate(ProgramNode &program);

  llvm::Module &getModule() { return *module; }
  llvm::LLVMContext &getContext() { return *context; }

 private:
  std::unique_ptr<llvm::LLVMContext> context;
  std::unique_ptr<llvm::Module> module;
  std::unique_ptr<llvm::IRBuilder<>> builder;

  struct Slot {
    llvm::AllocaInst *alloca;
    YarnType type;
  };

  std::vector<std::unordered_map<std::string, Slot>> scopes;
  std::unordered_map<std::string, YarnType> functionReturnTypes;

  /* Scope helpers */
  void pushScope();
  void popScope();
  void declareLocal(const std::string &name, llvm::AllocaInst *alloca, YarnType type);
  Slot *lookup(const std::string &name);

  /* Type helpers */
  llvm::Type *toLlvmType(YarnType type);

  /* Entry-block alloca (Kaleidoscope pattern) */
  llvm::AllocaInst *createEntryAlloca(llvm::Function *fn, const std::string &name, llvm::Type *ty);

  /* Runtime library */
  void declareRuntimeFunctions();

  /* Codegen dispatch */
  void codegenFunction(FunctionDeclarationNode &fn);
  void codegenStatement(ASTNode &stmt);
  void codegenBlock(BlockNode &block);

  struct ExprValue {
    llvm::Value *value;
    YarnType type;
  };
  ExprValue codegenExpr(ASTNode &expr);

  ExprValue codegenBinary(BinaryExpressionNode &node);
  ExprValue codegenUnary(UnaryExpressionNode &node);
  ExprValue codegenCall(FunctionCallNode &node);
  ExprValue codegenVariable(VariableNode &node);

  [[noreturn]] void fail(const std::string &msg);
};

/** @} */
