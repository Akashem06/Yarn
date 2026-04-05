#pragma once

/*******************************************************************************************************************************
 * @file   lexer.h
 *
 * @brief  Lexer header file
 *
 * @date   2025-05-01
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <string>
#include <unordered_map>

/* Inter-component Headers */

/* Intra-component Headers */
#include <lexer/tokens.h>

/**
 * @defgroup YarnCompilerLexer
 * @brief    Lexer library for the Yarn Compiler
 * @{
 */

class Lexer {
 private:
  std::string source;
  unsigned int sourceIndex;

  Token nextBufferedToken;
  bool hasBufferedToken = false;

  std::unordered_map<std::string, TokenType> typeMap;

  std::string readIdentifier();
  std::string readNumber();

  std::string readStringLiteral();
  std::string readCharLiteral();

  std::string readFunctionReturnType();

 public:
  Lexer(std::string &source);
  Token getNextToken();
};

/** @} */
