#pragma once

/*******************************************************************************************************************************
 * @file   parser.h
 *
 * @brief  Recursive descent parser for the Yarn MVP grammar (see docs/LANGUAGE.md)
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

/* Inter-component Headers */
#include <common/common.h>

/* Intra-component Headers */
#include <ast/ast.h>
#include <lexer/lexer.h>

/**
 * @defgroup YarnCompilerParser
 * @brief    Parser library for the Yarn Compiler
 * @{
 */

class ParseError : public std::runtime_error {
 public:
  u32 line;
  u32 col;

  ParseError(const std::string &msg, u32 line, u32 col)
      : std::runtime_error(msg), line(line), col(col) {}
};

class Parser {
 public:
  explicit Parser(Lexer &lexer);

  /**
   * @brief   Parse a whole program: a sequence of top-level function declarations.
   */
  std::unique_ptr<ProgramNode> parseProgram();

 private:
  Lexer &lexer;
  Token current;
  Token next;

  /* Token stream helpers */
  const Token &peek() const;
  const Token &peekNext() const;
  Token consume();
  bool check(TokenType type) const;
  bool checkNext(TokenType type) const;
  bool match(TokenType type);
  Token expect(TokenType type, const std::string &what);
  [[noreturn]] void error(const Token &tok, const std::string &msg);

  /* Grammar rules */
  std::unique_ptr<FunctionDeclarationNode> parseFunctionDecl();
  YarnType parseTypeKeyword();
  std::unique_ptr<BlockNode> parseBlock();
  NodePtr parseStatement();
  NodePtr parseVarDeclOrAssignmentOrExprStmt();
  NodePtr parseReturnStmt();
  NodePtr parseIfStmt();
  NodePtr parseWhileStmt();

  NodePtr parseExpression();
  NodePtr parseEquality();
  NodePtr parseComparison();
  NodePtr parseTerm();
  NodePtr parseFactor();
  NodePtr parseUnary();
  NodePtr parsePrimary();
};

/** @} */
