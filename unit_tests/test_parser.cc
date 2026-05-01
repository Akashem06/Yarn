/*******************************************************************************************************************************
 * @file   test_parser.cc
 *
 * @brief  Parser unit tests
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <memory>
#include <string>

/* Inter-component Headers */
#include <gtest/gtest.h>

/* Intra-component Headers */
#include <lexer/lexer.h>
#include <parser/parser.h>

namespace {

std::unique_ptr<ProgramNode> parseSource(std::string &src) {
  Lexer lexer(src);
  Parser parser(lexer);
  return parser.parseProgram();
}

}  // namespace

TEST(ParserTest, EmptyMainFunction) {
  std::string src = "func<i32> main() { return 0; }";
  auto program = parseSource(src);

  ASSERT_EQ(program->functions.size(), 1U);
  const auto &fn = program->functions[0];
  EXPECT_EQ(fn->name, "main");
  EXPECT_EQ(fn->returnType, YarnType::I32);
  EXPECT_TRUE(fn->parameters.empty());
  ASSERT_NE(fn->body, nullptr);
  ASSERT_EQ(fn->body->statements.size(), 1U);
  EXPECT_EQ(fn->body->statements[0]->getType(), ASTNodeType::ReturnStatement);
}

TEST(ParserTest, ParametersAndVarDecl) {
  std::string src = "func<i32> add(a: i32, b: i32) { c: i32 = a + b; return c; }";
  auto program = parseSource(src);

  ASSERT_EQ(program->functions.size(), 1U);
  const auto &fn = program->functions[0];
  ASSERT_EQ(fn->parameters.size(), 2U);
  EXPECT_EQ(fn->parameters[0].name, "a");
  EXPECT_EQ(fn->parameters[0].type, YarnType::I32);
  EXPECT_EQ(fn->parameters[1].name, "b");
  EXPECT_EQ(fn->parameters[1].type, YarnType::I32);

  ASSERT_EQ(fn->body->statements.size(), 2U);
  EXPECT_EQ(fn->body->statements[0]->getType(), ASTNodeType::VariableDecl);

  auto *decl = static_cast<VariableDeclNode *>(fn->body->statements[0].get());
  EXPECT_EQ(decl->name, "c");
  EXPECT_EQ(decl->declaredType, YarnType::I32);
  ASSERT_NE(decl->initializer, nullptr);
  EXPECT_EQ(decl->initializer->getType(), ASTNodeType::BinaryExpression);
}

TEST(ParserTest, BinaryExpressionPrecedence) {
  std::string src = "func<i32> main() { return 1 + 2 * 3; }";
  auto program = parseSource(src);

  ASSERT_EQ(program->functions.size(), 1U);
  auto *ret = static_cast<ReturnStatementNode *>(program->functions[0]->body->statements[0].get());
  ASSERT_NE(ret->expression, nullptr);
  ASSERT_EQ(ret->expression->getType(), ASTNodeType::BinaryExpression);

  auto *addNode = static_cast<BinaryExpressionNode *>(ret->expression.get());
  EXPECT_EQ(addNode->op, BinaryOp::Add);
  /* lhs is 1, rhs is (2 * 3) — multiplication binds tighter */
  ASSERT_EQ(addNode->lhs->getType(), ASTNodeType::IntLiteral);
  ASSERT_EQ(addNode->rhs->getType(), ASTNodeType::BinaryExpression);
  auto *mulNode = static_cast<BinaryExpressionNode *>(addNode->rhs.get());
  EXPECT_EQ(mulNode->op, BinaryOp::Mul);
}

TEST(ParserTest, ComparisonAndBoolLiteral) {
  std::string src = "func<bool> main() { return 3 < 4; }";
  auto program = parseSource(src);

  auto *ret = static_cast<ReturnStatementNode *>(program->functions[0]->body->statements[0].get());
  ASSERT_EQ(ret->expression->getType(), ASTNodeType::BinaryExpression);
  auto *cmp = static_cast<BinaryExpressionNode *>(ret->expression.get());
  EXPECT_EQ(cmp->op, BinaryOp::Lt);
}

TEST(ParserTest, IfElseStatement) {
  std::string src =
      "func<i32> main() { x: i32 = 1; if (x < 2) { return 10; } else { return 20; } }";
  auto program = parseSource(src);

  ASSERT_EQ(program->functions[0]->body->statements.size(), 2U);
  EXPECT_EQ(program->functions[0]->body->statements[1]->getType(), ASTNodeType::If);
  auto *ifNode = static_cast<IfNode *>(program->functions[0]->body->statements[1].get());
  ASSERT_NE(ifNode->condition, nullptr);
  ASSERT_NE(ifNode->thenBlock, nullptr);
  ASSERT_NE(ifNode->elseBlock, nullptr);
}

TEST(ParserTest, WhileLoopAndAssignment) {
  std::string src =
      "func<i32> main() { i: i32 = 0; while (i < 5) { i = i + 1; } return i; }";
  auto program = parseSource(src);

  const auto &stmts = program->functions[0]->body->statements;
  ASSERT_EQ(stmts.size(), 3U);
  EXPECT_EQ(stmts[0]->getType(), ASTNodeType::VariableDecl);
  EXPECT_EQ(stmts[1]->getType(), ASTNodeType::While);
  EXPECT_EQ(stmts[2]->getType(), ASTNodeType::ReturnStatement);

  auto *w = static_cast<WhileNode *>(stmts[1].get());
  auto *body = static_cast<BlockNode *>(w->body.get());
  ASSERT_EQ(body->statements.size(), 1U);
  EXPECT_EQ(body->statements[0]->getType(), ASTNodeType::Assignment);
}

TEST(ParserTest, FunctionCallExpression) {
  std::string src =
      "func<i32> add(a: i32, b: i32) { return a + b; }"
      "func<i32> main() { return add(1, 2); }";
  auto program = parseSource(src);

  ASSERT_EQ(program->functions.size(), 2U);
  auto *ret = static_cast<ReturnStatementNode *>(program->functions[1]->body->statements[0].get());
  ASSERT_EQ(ret->expression->getType(), ASTNodeType::FunctionCall);
  auto *call = static_cast<FunctionCallNode *>(ret->expression.get());
  EXPECT_EQ(call->functionName, "add");
  ASSERT_EQ(call->arguments.size(), 2U);
}

TEST(ParserTest, UnaryNegation) {
  std::string src = "func<i32> main() { return -5; }";
  auto program = parseSource(src);

  auto *ret = static_cast<ReturnStatementNode *>(program->functions[0]->body->statements[0].get());
  ASSERT_EQ(ret->expression->getType(), ASTNodeType::UnaryExpression);
  auto *un = static_cast<UnaryExpressionNode *>(ret->expression.get());
  EXPECT_EQ(un->op, UnaryOp::Neg);
  ASSERT_EQ(un->operand->getType(), ASTNodeType::IntLiteral);
}

TEST(ParserTest, ErrorOnMissingSemicolon) {
  std::string src = "func<i32> main() { return 0 }";
  EXPECT_THROW(parseSource(src), ParseError);
}

TEST(ParserTest, ErrorOnUnexpectedTopLevelToken) {
  std::string src = "x: i32 = 0;";
  EXPECT_THROW(parseSource(src), ParseError);
}
