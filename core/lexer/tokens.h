#pragma once

/*******************************************************************************************************************************
 * @file   tokens.h
 *
 * @brief  Token definitions and header file
 *
 * @date   2025-05-01
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <string>

/* Inter-component Headers */

/* Intra-component Headers */

/**
 * @defgroup YarnCompilerTokens
 * @brief    Tokens for the Yarn Compiler
 * @{
 */

/**
 * @brief   Token Types
 */
enum TokenType {
  TOKEN_FUNC,             /**< Example: func */
  TOKEN_FUNC_RETURN_TYPE, /**< Example: i32, f64 */
  TOKEN_IDENTIFIER,       /**< Example: main, x, y, etc. */
  TOKEN_LPAREN,           /**< Example: ( */
  TOKEN_RPAREN,           /**< Example: ) */
  TOKEN_LBRACE,           /**< Example: { */
  TOKEN_RBRACE,           /**< Example: } */
  TOKEN_SEMICOLON,        /**< Example: ; */
  TOKEN_ASSIGN,           /**< Example: = */
  TOKEN_COLON,            /**< Example: : */
  TOKEN_TYPE,             /**< Example: i32, f64 */
  TOKEN_INTEGER_LITERAL,  /**< Example: 10 */
  TOKEN_FLOAT_LITERAL,    /**< Example: 3.14 */
  TOKEN_STRING_LITERAL,   /**< Example: "Hello" */
  TOKEN_CHAR_LITERAL,     /**< Example: 'd' */
  TOKEN_PLUS,             /**< Example: + */
  TOKEN_MINUS,            /**< Example: - */
  TOKEN_STAR,             /**< Example: * */
  TOKEN_SLASH,            /**< Example: / */
  TOKEN_EOF               /**< End of input */
};

/**
 * @brief   Storage class for individual tokens
 */
struct Token {
  TokenType type;
  std::string value;
};

/** @} */
