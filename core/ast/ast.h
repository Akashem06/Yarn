#pragma once

/*******************************************************************************************************************************
 * @file   ast.h
 *
 * @brief  AST header file
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <memory>
#include <string>
#include <vector>

/* Inter-component Headers */
#include <common/common.h>

/* Intra-component Headers */

/**
 * @defgroup YarnCompilerAST
 * @brief    Abstract Syntax Tree for the Yarn Compiler
 * @{
 */

/**
 * @brief   Yarn source-level types. These are distinct from the host-side aliases in common/common.h.
 */
enum class YarnType {
  Unknown,
  I32,
  F64,
  Bool,
  Void
};

YarnType yarnTypeFromString(const std::string &name);
const char *yarnTypeToString(YarnType type);

/**
 * @brief   Binary operator kinds matching the MVP grammar.
 */
enum class BinaryOp {
  Add,
  Sub,
  Mul,
  Div,
  Eq,
  Neq,
  Lt,
  Le,
  Gt,
  Ge
};

/**
 * @brief   Unary operator kinds.
 */
enum class UnaryOp {
  Neg
};

enum class ASTNodeType {
  IntLiteral,
  FloatLiteral,
  BoolLiteral,
  Variable,
  BinaryExpression,
  UnaryExpression,
  FunctionCall,
  VariableDecl,
  Assignment,
  If,
  While,
  FunctionDeclaration,
  ReturnStatement,
  ExpressionStatement,
  Block,
  Program
};

/**
 * @brief   AST Node base class
 */
class ASTNode {
 public:
  u32 line = 0U;
  u32 col = 0U;

  virtual ~ASTNode() = default;
  virtual ASTNodeType getType() const = 0;
};

using NodePtr = std::unique_ptr<ASTNode>;

/**
 * @brief   Integer literal
 */
class IntLiteralNode : public ASTNode {
 public:
  i64 value;

  explicit IntLiteralNode(i64 v) : value(v) {}
  ASTNodeType getType() const override { return ASTNodeType::IntLiteral; }
};

/**
 * @brief   Float literal
 */
class FloatLiteralNode : public ASTNode {
 public:
  f64 value;

  explicit FloatLiteralNode(f64 v) : value(v) {}
  ASTNodeType getType() const override { return ASTNodeType::FloatLiteral; }
};

/**
 * @brief   Boolean literal
 */
class BoolLiteralNode : public ASTNode {
 public:
  bool value;

  explicit BoolLiteralNode(bool v) : value(v) {}
  ASTNodeType getType() const override { return ASTNodeType::BoolLiteral; }
};

/**
 * @brief   Variable reference
 */
class VariableNode : public ASTNode {
 public:
  std::string name;

  explicit VariableNode(std::string name) : name(std::move(name)) {}
  ASTNodeType getType() const override { return ASTNodeType::Variable; }
};

/**
 * @brief   Binary expression
 * @example x + y, a * b, p < q
 */
class BinaryExpressionNode : public ASTNode {
 public:
  BinaryOp op;
  NodePtr lhs;
  NodePtr rhs;

  BinaryExpressionNode(BinaryOp op, NodePtr lhs, NodePtr rhs)
      : op(op), lhs(std::move(lhs)), rhs(std::move(rhs)) {}
  ASTNodeType getType() const override { return ASTNodeType::BinaryExpression; }
};

/**
 * @brief   Unary expression
 * @example -x
 */
class UnaryExpressionNode : public ASTNode {
 public:
  UnaryOp op;
  NodePtr operand;

  UnaryExpressionNode(UnaryOp op, NodePtr operand) : op(op), operand(std::move(operand)) {}
  ASTNodeType getType() const override { return ASTNodeType::UnaryExpression; }
};

/**
 * @brief   Function call
 * @example foo(1, 2)
 */
class FunctionCallNode : public ASTNode {
 public:
  std::string functionName;
  std::vector<NodePtr> arguments;

  explicit FunctionCallNode(std::string name) : functionName(std::move(name)) {}
  ASTNodeType getType() const override { return ASTNodeType::FunctionCall; }
};

/**
 * @brief   Variable declaration
 * @example x: i32 = 10;
 */
class VariableDeclNode : public ASTNode {
 public:
  std::string name;
  YarnType declaredType;
  NodePtr initializer;

  VariableDeclNode(std::string name, YarnType type, NodePtr init)
      : name(std::move(name)), declaredType(type), initializer(std::move(init)) {}
  ASTNodeType getType() const override { return ASTNodeType::VariableDecl; }
};

/**
 * @brief   Assignment
 * @example x = expr;
 */
class AssignmentNode : public ASTNode {
 public:
  std::string name;
  NodePtr value;

  AssignmentNode(std::string name, NodePtr value)
      : name(std::move(name)), value(std::move(value)) {}
  ASTNodeType getType() const override { return ASTNodeType::Assignment; }
};

/**
 * @brief   If statement
 * @example if (cond) { ... } else { ... }
 */
class IfNode : public ASTNode {
 public:
  NodePtr condition;
  NodePtr thenBlock;
  NodePtr elseBlock; /**< may be nullptr */

  IfNode(NodePtr cond, NodePtr thenB, NodePtr elseB)
      : condition(std::move(cond)), thenBlock(std::move(thenB)), elseBlock(std::move(elseB)) {}
  ASTNodeType getType() const override { return ASTNodeType::If; }
};

/**
 * @brief   While statement
 * @example while (cond) { ... }
 */
class WhileNode : public ASTNode {
 public:
  NodePtr condition;
  NodePtr body;

  WhileNode(NodePtr cond, NodePtr body) : condition(std::move(cond)), body(std::move(body)) {}
  ASTNodeType getType() const override { return ASTNodeType::While; }
};

/**
 * @brief   Return statement
 * @example return x + y;
 */
class ReturnStatementNode : public ASTNode {
 public:
  NodePtr expression;

  explicit ReturnStatementNode(NodePtr expr) : expression(std::move(expr)) {}
  ASTNodeType getType() const override { return ASTNodeType::ReturnStatement; }
};

/**
 * @brief   Expression statement (e.g. a call used for its side effects)
 */
class ExpressionStatementNode : public ASTNode {
 public:
  NodePtr expression;

  explicit ExpressionStatementNode(NodePtr expr) : expression(std::move(expr)) {}
  ASTNodeType getType() const override { return ASTNodeType::ExpressionStatement; }
};

/**
 * @brief   Block
 * @example { stmt1; stmt2; ... }
 */
class BlockNode : public ASTNode {
 public:
  std::vector<NodePtr> statements;

  ASTNodeType getType() const override { return ASTNodeType::Block; }
};

/**
 * @brief   Function parameter
 */
struct Parameter {
  std::string name;
  YarnType type;
};

/**
 * @brief   Function declaration
 * @example func<i32> main() { ... }
 */
class FunctionDeclarationNode : public ASTNode {
 public:
  std::string name;
  std::vector<Parameter> parameters;
  YarnType returnType;
  std::unique_ptr<BlockNode> body;

  explicit FunctionDeclarationNode(std::string name) : name(std::move(name)), returnType(YarnType::Void) {}
  ASTNodeType getType() const override { return ASTNodeType::FunctionDeclaration; }
};

/**
 * @brief   Program: the top-level list of function declarations
 */
class ProgramNode : public ASTNode {
 public:
  std::vector<std::unique_ptr<FunctionDeclarationNode>> functions;

  ASTNodeType getType() const override { return ASTNodeType::Program; }
};

/** @} */
