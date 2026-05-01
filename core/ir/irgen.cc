/*******************************************************************************************************************************
 * @file   irgen.cc
 *
 * @brief  LLVM IR generation implementation for the Yarn MVP.
 *
 *         Uses the Kaleidoscope "mutable variables via alloca" pattern: every local (including
 *         parameters) is stored in an entry-block alloca and accessed via load/store, so control flow
 *         like `if`/`while` does not need explicit PHI nodes.
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <sstream>

/* Inter-component Headers */
#include <llvm/IR/Function.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_ostream.h>

/* Intra-component Headers */
#include <ir/irgen.h>

IRGenerator::IRGenerator(const std::string &moduleName) {
  context = std::make_unique<llvm::LLVMContext>();
  module = std::make_unique<llvm::Module>(moduleName, *context);
  builder = std::make_unique<llvm::IRBuilder<>>(*context);
}

void IRGenerator::fail(const std::string &msg) {
  throw IRGenError(msg);
}

void IRGenerator::pushScope() {
  scopes.emplace_back();
}

void IRGenerator::popScope() {
  scopes.pop_back();
}

void IRGenerator::declareLocal(const std::string &name, llvm::AllocaInst *alloca, YarnType type) {
  scopes.back()[name] = Slot{ alloca, type };
}

IRGenerator::Slot *IRGenerator::lookup(const std::string &name) {
  for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
    auto found = it->find(name);
    if (found != it->end()) {
      return &found->second;
    }
  }
  return nullptr;
}

llvm::Type *IRGenerator::toLlvmType(YarnType type) {
  switch (type) {
    case YarnType::I32:  return llvm::Type::getInt32Ty(*context);
    case YarnType::F64:  return llvm::Type::getDoubleTy(*context);
    case YarnType::Bool: return llvm::Type::getInt1Ty(*context);
    case YarnType::Void: return llvm::Type::getVoidTy(*context);
    default:
      fail("unknown Yarn type in irgen");
  }
}

llvm::AllocaInst *IRGenerator::createEntryAlloca(llvm::Function *fn, const std::string &name, llvm::Type *ty) {
  llvm::IRBuilder<> entry(&fn->getEntryBlock(), fn->getEntryBlock().begin());
  return entry.CreateAlloca(ty, nullptr, name);
}

void IRGenerator::declareRuntimeFunctions() {
  /* print_i32(i32) -> void */
  auto *printI32Ty = llvm::FunctionType::get(builder->getVoidTy(), {builder->getInt32Ty()}, false);
  llvm::Function::Create(printI32Ty, llvm::Function::ExternalLinkage, "print_i32", module.get());
  functionReturnTypes["print_i32"] = YarnType::Void;

  /* print_f64(f64) -> void */
  auto *printF64Ty = llvm::FunctionType::get(builder->getVoidTy(), {builder->getDoubleTy()}, false);
  llvm::Function::Create(printF64Ty, llvm::Function::ExternalLinkage, "print_f64", module.get());
  functionReturnTypes["print_f64"] = YarnType::Void;

  /* print_bool(i1 promoted to i32) -> void */
  auto *printBoolTy = llvm::FunctionType::get(builder->getVoidTy(), {builder->getInt32Ty()}, false);
  llvm::Function::Create(printBoolTy, llvm::Function::ExternalLinkage, "print_bool", module.get());
  functionReturnTypes["print_bool"] = YarnType::Void;
}

void IRGenerator::generate(ProgramNode &program) {
  /* Declare runtime library functions (print_i32, print_f64, print_bool). */
  declareRuntimeFunctions();

  /* First pass: declare all function prototypes so calls can resolve forward references. */
  for (auto &fn : program.functions) {
    std::vector<llvm::Type *> paramTypes;
    paramTypes.reserve(fn->parameters.size());
    for (const auto &p : fn->parameters) {
      paramTypes.push_back(toLlvmType(p.type));
    }
    llvm::Type *retTy = toLlvmType(fn->returnType);
    llvm::FunctionType *fty = llvm::FunctionType::get(retTy, paramTypes, false);
    llvm::Function *llvmFn = llvm::Function::Create(
        fty, llvm::Function::ExternalLinkage, fn->name, module.get());

    usize i = 0U;
    for (auto &arg : llvmFn->args()) {
      arg.setName(fn->parameters[i++].name);
    }

    functionReturnTypes[fn->name] = fn->returnType;
  }

  /* Second pass: emit bodies. */
  for (auto &fn : program.functions) {
    codegenFunction(*fn);
  }
}

void IRGenerator::codegenFunction(FunctionDeclarationNode &fn) {
  llvm::Function *llvmFn = module->getFunction(fn.name);
  if (llvmFn == nullptr) {
    fail("internal: function prototype not found for " + fn.name);
  }

  llvm::BasicBlock *entry = llvm::BasicBlock::Create(*context, "entry", llvmFn);
  builder->SetInsertPoint(entry);

  pushScope();

  /* Allocate space for each parameter and store the incoming argument there. */
  usize i = 0U;
  for (auto &arg : llvmFn->args()) {
    const Parameter &p = fn.parameters[i++];
    llvm::AllocaInst *slot = createEntryAlloca(llvmFn, p.name, toLlvmType(p.type));
    builder->CreateStore(&arg, slot);
    declareLocal(p.name, slot, p.type);
  }

  if (fn.body) {
    codegenBlock(*fn.body);
  }

  /* If the current block lacks a terminator, insert a default return so the IR is well-formed. */
  llvm::BasicBlock *currentBlock = builder->GetInsertBlock();
  if (currentBlock->getTerminator() == nullptr) {
    if (fn.returnType == YarnType::Void) {
      builder->CreateRetVoid();
    } else {
      builder->CreateRet(llvm::Constant::getNullValue(toLlvmType(fn.returnType)));
    }
  }

  popScope();

  if (llvm::verifyFunction(*llvmFn, &llvm::errs())) {
    fail("LLVM verification failed for function " + fn.name);
  }
}

void IRGenerator::codegenBlock(BlockNode &block) {
  pushScope();
  for (auto &stmt : block.statements) {
    codegenStatement(*stmt);
    /* If a statement produced a terminator (e.g. return), stop emitting the rest of the block. */
    if (builder->GetInsertBlock()->getTerminator() != nullptr) {
      break;
    }
  }
  popScope();
}

void IRGenerator::codegenStatement(ASTNode &stmt) {
  switch (stmt.getType()) {
    case ASTNodeType::VariableDecl: {
      auto &decl = static_cast<VariableDeclNode &>(stmt);
      ExprValue init = codegenExpr(*decl.initializer);
      if (init.type != decl.declaredType) {
        fail("type mismatch in declaration of `" + decl.name + "`");
      }
      llvm::Function *fn = builder->GetInsertBlock()->getParent();
      llvm::AllocaInst *slot = createEntryAlloca(fn, decl.name, toLlvmType(decl.declaredType));
      builder->CreateStore(init.value, slot);
      declareLocal(decl.name, slot, decl.declaredType);
      return;
    }

    case ASTNodeType::Assignment: {
      auto &assign = static_cast<AssignmentNode &>(stmt);
      Slot *slot = lookup(assign.name);
      if (slot == nullptr) {
        fail("assignment to undeclared variable `" + assign.name + "`");
      }
      ExprValue rhs = codegenExpr(*assign.value);
      if (rhs.type != slot->type) {
        fail("type mismatch in assignment to `" + assign.name + "`");
      }
      builder->CreateStore(rhs.value, slot->alloca);
      return;
    }

    case ASTNodeType::ReturnStatement: {
      auto &ret = static_cast<ReturnStatementNode &>(stmt);
      ExprValue v = codegenExpr(*ret.expression);
      builder->CreateRet(v.value);
      return;
    }

    case ASTNodeType::If: {
      auto &ifNode = static_cast<IfNode &>(stmt);
      ExprValue cond = codegenExpr(*ifNode.condition);
      if (cond.type != YarnType::Bool) {
        fail("`if` condition must be bool");
      }
      llvm::Function *fn = builder->GetInsertBlock()->getParent();
      llvm::BasicBlock *thenBB = llvm::BasicBlock::Create(*context, "if.then", fn);
      llvm::BasicBlock *elseBB = llvm::BasicBlock::Create(*context, "if.else", fn);
      llvm::BasicBlock *mergeBB = llvm::BasicBlock::Create(*context, "if.end", fn);

      builder->CreateCondBr(cond.value, thenBB, elseBB);

      builder->SetInsertPoint(thenBB);
      codegenBlock(static_cast<BlockNode &>(*ifNode.thenBlock));
      if (builder->GetInsertBlock()->getTerminator() == nullptr) {
        builder->CreateBr(mergeBB);
      }

      builder->SetInsertPoint(elseBB);
      if (ifNode.elseBlock) {
        codegenBlock(static_cast<BlockNode &>(*ifNode.elseBlock));
      }
      if (builder->GetInsertBlock()->getTerminator() == nullptr) {
        builder->CreateBr(mergeBB);
      }

      builder->SetInsertPoint(mergeBB);
      return;
    }

    case ASTNodeType::While: {
      auto &w = static_cast<WhileNode &>(stmt);
      llvm::Function *fn = builder->GetInsertBlock()->getParent();
      llvm::BasicBlock *condBB = llvm::BasicBlock::Create(*context, "while.cond", fn);
      llvm::BasicBlock *bodyBB = llvm::BasicBlock::Create(*context, "while.body", fn);
      llvm::BasicBlock *endBB = llvm::BasicBlock::Create(*context, "while.end", fn);

      builder->CreateBr(condBB);

      builder->SetInsertPoint(condBB);
      ExprValue cond = codegenExpr(*w.condition);
      if (cond.type != YarnType::Bool) {
        fail("`while` condition must be bool");
      }
      builder->CreateCondBr(cond.value, bodyBB, endBB);

      builder->SetInsertPoint(bodyBB);
      codegenBlock(static_cast<BlockNode &>(*w.body));
      if (builder->GetInsertBlock()->getTerminator() == nullptr) {
        builder->CreateBr(condBB);
      }

      builder->SetInsertPoint(endBB);
      return;
    }

    case ASTNodeType::ExpressionStatement: {
      auto &es = static_cast<ExpressionStatementNode &>(stmt);
      codegenExpr(*es.expression);
      return;
    }

    case ASTNodeType::Block: {
      codegenBlock(static_cast<BlockNode &>(stmt));
      return;
    }

    default:
      fail("unsupported statement kind in irgen");
  }
}

IRGenerator::ExprValue IRGenerator::codegenExpr(ASTNode &expr) {
  switch (expr.getType()) {
    case ASTNodeType::IntLiteral: {
      auto &lit = static_cast<IntLiteralNode &>(expr);
      llvm::Value *v = llvm::ConstantInt::get(toLlvmType(YarnType::I32),
                                              static_cast<uint64_t>(lit.value), true);
      return { v, YarnType::I32 };
    }
    case ASTNodeType::FloatLiteral: {
      auto &lit = static_cast<FloatLiteralNode &>(expr);
      llvm::Value *v = llvm::ConstantFP::get(toLlvmType(YarnType::F64), lit.value);
      return { v, YarnType::F64 };
    }
    case ASTNodeType::BoolLiteral: {
      auto &lit = static_cast<BoolLiteralNode &>(expr);
      llvm::Value *v = llvm::ConstantInt::get(toLlvmType(YarnType::Bool), lit.value ? 1U : 0U);
      return { v, YarnType::Bool };
    }
    case ASTNodeType::Variable:
      return codegenVariable(static_cast<VariableNode &>(expr));
    case ASTNodeType::BinaryExpression:
      return codegenBinary(static_cast<BinaryExpressionNode &>(expr));
    case ASTNodeType::UnaryExpression:
      return codegenUnary(static_cast<UnaryExpressionNode &>(expr));
    case ASTNodeType::FunctionCall:
      return codegenCall(static_cast<FunctionCallNode &>(expr));
    default:
      fail("unsupported expression kind in irgen");
  }
}

IRGenerator::ExprValue IRGenerator::codegenVariable(VariableNode &node) {
  Slot *slot = lookup(node.name);
  if (slot == nullptr) {
    fail("use of undeclared variable `" + node.name + "`");
  }
  llvm::Value *loaded = builder->CreateLoad(toLlvmType(slot->type), slot->alloca, node.name);
  return { loaded, slot->type };
}

IRGenerator::ExprValue IRGenerator::codegenBinary(BinaryExpressionNode &node) {
  ExprValue lhs = codegenExpr(*node.lhs);
  ExprValue rhs = codegenExpr(*node.rhs);

  if (lhs.type != rhs.type) {
    fail("binary operator operands must have the same type");
  }

  const bool isFloat = (lhs.type == YarnType::F64);
  const bool isInt = (lhs.type == YarnType::I32);
  const bool isBool = (lhs.type == YarnType::Bool);

  switch (node.op) {
    case BinaryOp::Add:
      if (!(isFloat || isInt)) fail("`+` requires numeric operands");
      return { isFloat ? builder->CreateFAdd(lhs.value, rhs.value, "faddtmp")
                       : builder->CreateAdd(lhs.value, rhs.value, "addtmp"),
               lhs.type };
    case BinaryOp::Sub:
      if (!(isFloat || isInt)) fail("`-` requires numeric operands");
      return { isFloat ? builder->CreateFSub(lhs.value, rhs.value, "fsubtmp")
                       : builder->CreateSub(lhs.value, rhs.value, "subtmp"),
               lhs.type };
    case BinaryOp::Mul:
      if (!(isFloat || isInt)) fail("`*` requires numeric operands");
      return { isFloat ? builder->CreateFMul(lhs.value, rhs.value, "fmultmp")
                       : builder->CreateMul(lhs.value, rhs.value, "multmp"),
               lhs.type };
    case BinaryOp::Div:
      if (!(isFloat || isInt)) fail("`/` requires numeric operands");
      return { isFloat ? builder->CreateFDiv(lhs.value, rhs.value, "fdivtmp")
                       : builder->CreateSDiv(lhs.value, rhs.value, "sdivtmp"),
               lhs.type };

    case BinaryOp::Eq:
      if (isFloat)
        return { builder->CreateFCmpOEQ(lhs.value, rhs.value, "feqtmp"), YarnType::Bool };
      if (isInt || isBool)
        return { builder->CreateICmpEQ(lhs.value, rhs.value, "eqtmp"), YarnType::Bool };
      fail("`==` unsupported for these operand types");
    case BinaryOp::Neq:
      if (isFloat)
        return { builder->CreateFCmpONE(lhs.value, rhs.value, "fnetmp"), YarnType::Bool };
      if (isInt || isBool)
        return { builder->CreateICmpNE(lhs.value, rhs.value, "netmp"), YarnType::Bool };
      fail("`!=` unsupported for these operand types");
    case BinaryOp::Lt:
      if (!(isFloat || isInt)) fail("`<` requires numeric operands");
      return { isFloat ? builder->CreateFCmpOLT(lhs.value, rhs.value, "flttmp")
                       : builder->CreateICmpSLT(lhs.value, rhs.value, "lttmp"),
               YarnType::Bool };
    case BinaryOp::Le:
      if (!(isFloat || isInt)) fail("`<=` requires numeric operands");
      return { isFloat ? builder->CreateFCmpOLE(lhs.value, rhs.value, "fletmp")
                       : builder->CreateICmpSLE(lhs.value, rhs.value, "letmp"),
               YarnType::Bool };
    case BinaryOp::Gt:
      if (!(isFloat || isInt)) fail("`>` requires numeric operands");
      return { isFloat ? builder->CreateFCmpOGT(lhs.value, rhs.value, "fgttmp")
                       : builder->CreateICmpSGT(lhs.value, rhs.value, "gttmp"),
               YarnType::Bool };
    case BinaryOp::Ge:
      if (!(isFloat || isInt)) fail("`>=` requires numeric operands");
      return { isFloat ? builder->CreateFCmpOGE(lhs.value, rhs.value, "fgetmp")
                       : builder->CreateICmpSGE(lhs.value, rhs.value, "getmp"),
               YarnType::Bool };
  }
  fail("unhandled binary op");
}

IRGenerator::ExprValue IRGenerator::codegenUnary(UnaryExpressionNode &node) {
  ExprValue operand = codegenExpr(*node.operand);
  switch (node.op) {
    case UnaryOp::Neg:
      if (operand.type == YarnType::F64) {
        return { builder->CreateFNeg(operand.value, "fnegtmp"), YarnType::F64 };
      }
      if (operand.type == YarnType::I32) {
        return { builder->CreateNeg(operand.value, "negtmp"), YarnType::I32 };
      }
      fail("unary `-` requires a numeric operand");
  }
  fail("unhandled unary op");
}

IRGenerator::ExprValue IRGenerator::codegenCall(FunctionCallNode &node) {
  std::string resolvedName = node.functionName;

  /* Dispatch print(x) to the type-specific runtime function. */
  if (resolvedName == "print" && node.arguments.size() == 1) {
    ExprValue arg = codegenExpr(*node.arguments[0]);
    switch (arg.type) {
      case YarnType::I32:  resolvedName = "print_i32"; break;
      case YarnType::F64:  resolvedName = "print_f64"; break;
      case YarnType::Bool: resolvedName = "print_bool"; break;
      default:
        fail("print() does not support this argument type");
    }

    llvm::Function *callee = module->getFunction(resolvedName);
    llvm::Value *argVal = arg.value;

    /* print_bool expects i32, so zero-extend i1 → i32. */
    if (arg.type == YarnType::Bool) {
      argVal = builder->CreateZExt(argVal, builder->getInt32Ty(), "boolext");
    }

    builder->CreateCall(callee, {argVal});
    return { llvm::Constant::getNullValue(builder->getInt32Ty()), YarnType::Void };
  }

  llvm::Function *callee = module->getFunction(resolvedName);
  if (callee == nullptr) {
    fail("call to unknown function `" + resolvedName + "`");
  }
  if (callee->arg_size() != node.arguments.size()) {
    fail("argument count mismatch in call to `" + resolvedName + "`");
  }

  std::vector<llvm::Value *> argValues;
  argValues.reserve(node.arguments.size());
  usize idx = 0U;
  for (auto &argExpr : node.arguments) {
    ExprValue av = codegenExpr(*argExpr);
    llvm::Type *expected = callee->getFunctionType()->getParamType(idx);
    if (av.value->getType() != expected) {
      fail("argument type mismatch in call to `" + resolvedName + "`");
    }
    argValues.push_back(av.value);
    idx++;
  }

  auto it = functionReturnTypes.find(resolvedName);
  YarnType retType = (it != functionReturnTypes.end()) ? it->second : YarnType::Unknown;

  llvm::Value *call = builder->CreateCall(callee, argValues,
                                          retType == YarnType::Void ? "" : "calltmp");
  return { call, retType };
}
