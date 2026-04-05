/*******************************************************************************************************************************
 * @file   lexer.cc
 *
 * @brief  Lexer source file
 *
 * @date   2025-05-01
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <iostream>

/* Inter-component Headers */

/* Intra-component Headers */
#include <lexer/lexer.h>

std::string Lexer::readIdentifier() {
  unsigned int start_index = sourceIndex;

  while (sourceIndex < source.size() && (isalnum(source[sourceIndex]) || source[sourceIndex] == '_')) {
    sourceIndex++;
  }

  return source.substr(start_index, sourceIndex - start_index);
}

std::string Lexer::readNumber() {
  unsigned int start_index = sourceIndex;

  while (sourceIndex < source.size() && isdigit(source[sourceIndex])) {
    sourceIndex++;
  }

  if (sourceIndex < source.size() && source[sourceIndex] == '.') {
    sourceIndex++; /* Skip the dot and keep going */

    while (sourceIndex < source.size() && isdigit(source[sourceIndex])) {
      sourceIndex++;
    }
  }

  return source.substr(start_index, sourceIndex - start_index);
}

std::string Lexer::readStringLiteral() {
  /* Skip the opening '"' */
  sourceIndex++;
  unsigned int start_index = sourceIndex;

  while (sourceIndex < source.size() && source[sourceIndex] != '"') {
    if (source[sourceIndex] == '\\' && sourceIndex + 1U < source.size()) {
      sourceIndex++; /* Skip the escape character */
    }

    if (source[sourceIndex] == '"') {
      break;
    }

    sourceIndex++;
  }

  if (source[sourceIndex] == '"') {
    sourceIndex++; /* Skip the closing '"' */
  }

  /* Return string inside quotations */
  return source.substr(start_index, sourceIndex - start_index - 1U);
}

std::string Lexer::readCharLiteral() {
  unsigned int start_index = sourceIndex;
  sourceIndex++; /* Skip the opening quote */

  /* Since characters are exactly length of one */
  if (sourceIndex < source.size() && source[sourceIndex] != '\'') {
    sourceIndex++; /* Move past the character */
  }

  if (source[sourceIndex] == '\'') {
    sourceIndex++;
  }

  return source.substr(start_index + 1U, sourceIndex - start_index - 2U);
}

std::string Lexer::readFunctionReturnType() {
  if (source[sourceIndex] != '<') {
    std::cout << source[sourceIndex] << std::endl;
    std::cerr << "Function return type not declared" << std::endl;
    exit(1);
  }

  sourceIndex++; /* Skip the opening '<' */
  unsigned int start_index = sourceIndex;

  /* Read the content from < to > */
  while (sourceIndex < source.size() && (isalnum(source[sourceIndex]) || source[sourceIndex] == '_')) {
    sourceIndex++;
  }

  std::string typeName = source.substr(start_index, sourceIndex - start_index);

  /* Skip the closing '>' */
  sourceIndex++;

  if (typeMap.find(typeName) == typeMap.end()) {
    std::cerr << "Unknown return type: " << typeName << "\n";
    exit(1);
  }

  return typeName;
}

Lexer::Lexer(std::string &source) {
  this->source = source;
  this->sourceIndex = 0U;
  this->hasBufferedToken = false;

  typeMap["i32"] = TOKEN_TYPE;
  typeMap["f64"] = TOKEN_TYPE;
  typeMap["string"] = TOKEN_TYPE;
}

Token Lexer::getNextToken() {
  if (hasBufferedToken) {
    hasBufferedToken = false;
    return nextBufferedToken;
  }

  while (sourceIndex < source.size() && isspace(source[sourceIndex])) {
    sourceIndex++;
  }

  if (sourceIndex >= source.size()) {
    /* Reached the end of the source */
    return { TOKEN_EOF, "" };
  }

  char currentChar = source[sourceIndex];

  /* Handle identifiers and keywords*/
  if (isalpha(currentChar)) {
    std::string value = readIdentifier();

    if (value == "func") {
      this->nextBufferedToken = { TOKEN_FUNC_RETURN_TYPE, readFunctionReturnType() };
      this->hasBufferedToken = true;

      return { TOKEN_FUNC, "func" };
    } else if (typeMap.find(value) != typeMap.end()) {
      return { typeMap[value], value };
    } else {
      return { TOKEN_IDENTIFIER, value };
    }
  }

  /* Handle number literals */
  if (isdigit(currentChar)) {
    std::string value = readNumber();

    if (value.find('.') != std::string::npos) {
      return { TOKEN_FLOAT_LITERAL, value };
    } else {
      return { TOKEN_INTEGER_LITERAL, value };
    }
  }

  /* Handle string literals */
  if (currentChar == '"') {
    std::string value = readStringLiteral();
    return { TOKEN_STRING_LITERAL, value };
  }

  /* Handle character literals */
  if (currentChar == '\'') {
    std::string value = readCharLiteral();
    return { TOKEN_CHAR_LITERAL, value };
  }

  switch (currentChar) {
    case '(': {
      sourceIndex++;
      return { TOKEN_LPAREN, "(" };
    }
    case ')': {
      sourceIndex++;
      return { TOKEN_RPAREN, ")" };
    }
    case '{': {
      sourceIndex++;
      return { TOKEN_LBRACE, "{" };
    }
    case '}': {
      sourceIndex++;
      return { TOKEN_RBRACE, "}" };
    }
    case ';': {
      sourceIndex++;
      return { TOKEN_SEMICOLON, ";" };
    }
    case '=': {
      sourceIndex++;
      return { TOKEN_ASSIGN, "=" };
    }
    case ':': {
      sourceIndex++;
      return { TOKEN_COLON, ":" };
    }
    case '+': {
      sourceIndex++;
      return { TOKEN_PLUS, "+" };
    }
    case '-': {
      sourceIndex++;
      return { TOKEN_MINUS, "-" };
    }
    case '*': {
      sourceIndex++;
      return { TOKEN_STAR, "*" };
    }
    case '/': {
      sourceIndex++;
      return { TOKEN_SLASH, "/" };
    }
    default:
      std::cerr << "Unexpected character: " << currentChar << "\n";
      exit(1);
  }
}
