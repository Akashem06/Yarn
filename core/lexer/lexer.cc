/*******************************************************************************************************************************
 * @file   lexer.cc
 *
 * @brief  Lexer source file
 *
 * @date   2025-05-01
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <cctype>
#include <iostream>

/* Inter-component Headers */

/* Intra-component Headers */
#include <lexer/lexer.h>

void Lexer::advance() {
  if (sourceIndex >= source.size()) {
    return;
  }

  if (source[sourceIndex] == '\n') {
    line++;
    col = 1U;
  } else {
    col++;
  }
  sourceIndex++;
}

void Lexer::skipWhitespaceAndComments() {
  while (sourceIndex < source.size()) {
    char c = source[sourceIndex];

    if (isspace(static_cast<unsigned char>(c))) {
      advance();
      continue;
    }

    /* Line comment: // ... to end of line */
    if (c == '/' && sourceIndex + 1U < source.size() && source[sourceIndex + 1U] == '/') {
      while (sourceIndex < source.size() && source[sourceIndex] != '\n') {
        advance();
      }
      continue;
    }

    break;
  }
}

std::string Lexer::readIdentifier() {
  u32 start_index = sourceIndex;

  while (sourceIndex < source.size() && (isalnum(source[sourceIndex]) || source[sourceIndex] == '_')) {
    advance();
  }

  return source.substr(start_index, sourceIndex - start_index);
}

std::string Lexer::readNumber() {
  u32 start_index = sourceIndex;

  while (sourceIndex < source.size() && isdigit(source[sourceIndex])) {
    advance();
  }

  if (sourceIndex < source.size() && source[sourceIndex] == '.') {
    advance(); /* Skip the dot and keep going */

    while (sourceIndex < source.size() && isdigit(source[sourceIndex])) {
      advance();
    }
  }

  return source.substr(start_index, sourceIndex - start_index);
}

std::string Lexer::readStringLiteral() {
  /* Skip the opening '"' */
  advance();
  u32 start_index = sourceIndex;

  while (sourceIndex < source.size() && source[sourceIndex] != '"') {
    if (source[sourceIndex] == '\\' && sourceIndex + 1U < source.size()) {
      advance(); /* Skip the escape character */
    }

    if (source[sourceIndex] == '"') {
      break;
    }

    advance();
  }

  u32 end_index = sourceIndex;
  if (sourceIndex < source.size() && source[sourceIndex] == '"') {
    advance(); /* Skip the closing '"' */
  }

  return source.substr(start_index, end_index - start_index);
}

std::string Lexer::readCharLiteral() {
  advance(); /* Skip the opening quote */
  u32 start_index = sourceIndex;

  /* Since characters are exactly length of one */
  if (sourceIndex < source.size() && source[sourceIndex] != '\'') {
    advance(); /* Move past the character */
  }

  u32 end_index = sourceIndex;
  if (sourceIndex < source.size() && source[sourceIndex] == '\'') {
    advance();
  }

  return source.substr(start_index, end_index - start_index);
}

std::string Lexer::readFunctionReturnType() {
  if (source[sourceIndex] != '<') {
    std::cerr << "Function return type not declared at line " << line << ":" << col << std::endl;
    exit(1);
  }

  advance(); /* Skip the opening '<' */
  u32 start_index = sourceIndex;

  /* Read the content from < to > */
  while (sourceIndex < source.size() && (isalnum(source[sourceIndex]) || source[sourceIndex] == '_')) {
    advance();
  }

  std::string typeName = source.substr(start_index, sourceIndex - start_index);

  /* Skip the closing '>' */
  if (sourceIndex < source.size() && source[sourceIndex] == '>') {
    advance();
  }

  if (typeMap.find(typeName) == typeMap.end()) {
    std::cerr << "Unknown return type: " << typeName << " at line " << line << ":" << col << "\n";
    exit(1);
  }

  return typeName;
}

Lexer::Lexer(std::string &source) {
  this->source = source;
  this->sourceIndex = 0U;
  this->line = 1U;
  this->col = 1U;
  this->hasBufferedToken = false;

  typeMap["i32"] = TOKEN_TYPE;
  typeMap["f64"] = TOKEN_TYPE;
  typeMap["bool"] = TOKEN_TYPE;
  typeMap["string"] = TOKEN_TYPE;

  keywordMap["return"] = TOKEN_RETURN;
  keywordMap["if"] = TOKEN_IF;
  keywordMap["else"] = TOKEN_ELSE;
  keywordMap["while"] = TOKEN_WHILE;
  keywordMap["true"] = TOKEN_TRUE;
  keywordMap["false"] = TOKEN_FALSE;
}

Token Lexer::getNextToken() {
  if (hasBufferedToken) {
    hasBufferedToken = false;
    return nextBufferedToken;
  }

  skipWhitespaceAndComments();

  u32 tokenLine = line;
  u32 tokenCol = col;

  if (sourceIndex >= source.size()) {
    return { TOKEN_EOF, "", tokenLine, tokenCol };
  }

  char currentChar = source[sourceIndex];

  /* Handle identifiers and keywords */
  if (isalpha(static_cast<unsigned char>(currentChar)) || currentChar == '_') {
    std::string value = readIdentifier();

    if (value == "func") {
      std::string retType = readFunctionReturnType();
      this->nextBufferedToken = { TOKEN_FUNC_RETURN_TYPE, retType, tokenLine, tokenCol };
      this->hasBufferedToken = true;
      return { TOKEN_FUNC, "func", tokenLine, tokenCol };
    }

    auto kwIt = keywordMap.find(value);
    if (kwIt != keywordMap.end()) {
      return { kwIt->second, value, tokenLine, tokenCol };
    }

    auto typeIt = typeMap.find(value);
    if (typeIt != typeMap.end()) {
      return { typeIt->second, value, tokenLine, tokenCol };
    }

    return { TOKEN_IDENTIFIER, value, tokenLine, tokenCol };
  }

  /* Handle number literals */
  if (isdigit(static_cast<unsigned char>(currentChar))) {
    std::string value = readNumber();

    if (value.find('.') != std::string::npos) {
      return { TOKEN_FLOAT_LITERAL, value, tokenLine, tokenCol };
    }
    return { TOKEN_INTEGER_LITERAL, value, tokenLine, tokenCol };
  }

  /* Handle string literals */
  if (currentChar == '"') {
    std::string value = readStringLiteral();
    return { TOKEN_STRING_LITERAL, value, tokenLine, tokenCol };
  }

  /* Handle character literals */
  if (currentChar == '\'') {
    std::string value = readCharLiteral();
    return { TOKEN_CHAR_LITERAL, value, tokenLine, tokenCol };
  }

  switch (currentChar) {
    case '(':
      advance();
      return { TOKEN_LPAREN, "(", tokenLine, tokenCol };
    case ')':
      advance();
      return { TOKEN_RPAREN, ")", tokenLine, tokenCol };
    case '{':
      advance();
      return { TOKEN_LBRACE, "{", tokenLine, tokenCol };
    case '}':
      advance();
      return { TOKEN_RBRACE, "}", tokenLine, tokenCol };
    case ';':
      advance();
      return { TOKEN_SEMICOLON, ";", tokenLine, tokenCol };
    case ',':
      advance();
      return { TOKEN_COMMA, ",", tokenLine, tokenCol };
    case ':':
      advance();
      return { TOKEN_COLON, ":", tokenLine, tokenCol };
    case '+':
      advance();
      return { TOKEN_PLUS, "+", tokenLine, tokenCol };
    case '-':
      advance();
      return { TOKEN_MINUS, "-", tokenLine, tokenCol };
    case '*':
      advance();
      return { TOKEN_STAR, "*", tokenLine, tokenCol };
    case '/':
      advance();
      return { TOKEN_SLASH, "/", tokenLine, tokenCol };
    case '=':
      advance();
      if (sourceIndex < source.size() && source[sourceIndex] == '=') {
        advance();
        return { TOKEN_EQ, "==", tokenLine, tokenCol };
      }
      return { TOKEN_ASSIGN, "=", tokenLine, tokenCol };
    case '!':
      advance();
      if (sourceIndex < source.size() && source[sourceIndex] == '=') {
        advance();
        return { TOKEN_NEQ, "!=", tokenLine, tokenCol };
      }
      std::cerr << "Unexpected character '!' at line " << tokenLine << ":" << tokenCol << "\n";
      exit(1);
    case '<':
      advance();
      if (sourceIndex < source.size() && source[sourceIndex] == '=') {
        advance();
        return { TOKEN_LE, "<=", tokenLine, tokenCol };
      }
      return { TOKEN_LT, "<", tokenLine, tokenCol };
    case '>':
      advance();
      if (sourceIndex < source.size() && source[sourceIndex] == '=') {
        advance();
        return { TOKEN_GE, ">=", tokenLine, tokenCol };
      }
      return { TOKEN_GT, ">", tokenLine, tokenCol };
    default:
      std::cerr << "Unexpected character '" << currentChar << "' at line " << tokenLine << ":" << tokenCol << "\n";
      exit(1);
  }
}
