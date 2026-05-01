/*******************************************************************************************************************************
 * @file   parser.cc
 *
 * @brief  Recursive descent parser implementation for the Yarn MVP grammar
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <cstdlib>
#include <sstream>
#include <utility>

/* Inter-component Headers */

/* Intra-component Headers */
#include <parser/parser.h>

Parser::Parser(Lexer &lexer) : lexer(lexer) {
  current = lexer.getNextToken();
  next = lexer.getNextToken();
}

const Token &Parser::peek() const {
  return current;
}

const Token &Parser::peekNext() const {
  return next;
}

Token Parser::consume() {
  Token prev = current;
  current = next;
  next = lexer.getNextToken();
  return prev;
}

bool Parser::check(TokenType type) const {
  return current.type == type;
}

bool Parser::checkNext(TokenType type) const {
  return next.type == type;
}

bool Parser::match(TokenType type) {
  if (check(type)) {
    consume();
    return true;
  }
  return false;
}

Token Parser::expect(TokenType type, const std::string &what) {
  if (!check(type)) {
    error(current, "expected " + what + ", got '" + current.value + "'");
  }
  return consume();
}

void Parser::error(const Token &tok, const std::string &msg) {
  std::ostringstream oss;
  oss << "parse error at " << tok.line << ":" << tok.col << ": " << msg;
  throw ParseError(oss.str(), tok.line, tok.col);
}

std::unique_ptr<ProgramNode> Parser::parseProgram() {
  auto program = std::make_unique<ProgramNode>();
  program->line = current.line;
  program->col = current.col;

  while (!check(TOKEN_EOF)) {
    if (!check(TOKEN_FUNC)) {
      error(current, "expected top-level function declaration (`func<...>`)");
    }
    program->functions.push_back(parseFunctionDecl());
  }

  return program;
}

std::unique_ptr<FunctionDeclarationNode> Parser::parseFunctionDecl() {
  Token funcTok = expect(TOKEN_FUNC, "`func`");
  Token retTypeTok = expect(TOKEN_FUNC_RETURN_TYPE, "return type in `func<...>`");

  YarnType retType = yarnTypeFromString(retTypeTok.value);
  if (retType == YarnType::Unknown) {
    error(retTypeTok, "unknown return type `" + retTypeTok.value + "`");
  }

  Token nameTok = expect(TOKEN_IDENTIFIER, "function name");

  auto fn = std::make_unique<FunctionDeclarationNode>(nameTok.value);
  fn->line = funcTok.line;
  fn->col = funcTok.col;
  fn->returnType = retType;

  expect(TOKEN_LPAREN, "`(`");
  if (!check(TOKEN_RPAREN)) {
    while (true) {
      Token paramName = expect(TOKEN_IDENTIFIER, "parameter name");
      expect(TOKEN_COLON, "`:` between parameter name and type");
      YarnType paramType = parseTypeKeyword();
      fn->parameters.push_back({ paramName.value, paramType });

      if (!match(TOKEN_COMMA)) {
        break;
      }
    }
  }
  expect(TOKEN_RPAREN, "`)`");

  fn->body = parseBlock();
  return fn;
}

YarnType Parser::parseTypeKeyword() {
  if (!check(TOKEN_TYPE)) {
    error(current, "expected a type keyword (i32, f64, bool)");
  }
  Token t = consume();
  YarnType ty = yarnTypeFromString(t.value);
  if (ty == YarnType::Unknown || ty == YarnType::Void) {
    error(t, "unsupported type `" + t.value + "` in MVP");
  }
  return ty;
}

std::unique_ptr<BlockNode> Parser::parseBlock() {
  Token lbrace = expect(TOKEN_LBRACE, "`{`");
  auto block = std::make_unique<BlockNode>();
  block->line = lbrace.line;
  block->col = lbrace.col;

  while (!check(TOKEN_RBRACE) && !check(TOKEN_EOF)) {
    block->statements.push_back(parseStatement());
  }
  expect(TOKEN_RBRACE, "`}`");
  return block;
}

NodePtr Parser::parseStatement() {
  if (check(TOKEN_RETURN)) return parseReturnStmt();
  if (check(TOKEN_IF))     return parseIfStmt();
  if (check(TOKEN_WHILE))  return parseWhileStmt();
  return parseVarDeclOrAssignmentOrExprStmt();
}

NodePtr Parser::parseVarDeclOrAssignmentOrExprStmt() {
  /*
   * An identifier at statement position may start any of:
   *   var_decl:   IDENT ':' TYPE '=' expr ';'
   *   assignment: IDENT '=' expr ';'
   *   expr_stmt:  expr ';'   (e.g. a function call)
   */
  if (check(TOKEN_IDENTIFIER) && checkNext(TOKEN_COLON)) {
    Token nameTok = consume();                /* identifier */
    consume();                                /* ':' */
    YarnType ty = parseTypeKeyword();
    expect(TOKEN_ASSIGN, "`=`");
    NodePtr init = parseExpression();
    expect(TOKEN_SEMICOLON, "`;`");

    auto decl = std::make_unique<VariableDeclNode>(nameTok.value, ty, std::move(init));
    decl->line = nameTok.line;
    decl->col = nameTok.col;
    return decl;
  }

  if (check(TOKEN_IDENTIFIER) && checkNext(TOKEN_ASSIGN)) {
    Token nameTok = consume();                /* identifier */
    consume();                                /* '=' */
    NodePtr value = parseExpression();
    expect(TOKEN_SEMICOLON, "`;`");

    auto assign = std::make_unique<AssignmentNode>(nameTok.value, std::move(value));
    assign->line = nameTok.line;
    assign->col = nameTok.col;
    return assign;
  }

  /* Expression statement */
  u32 stmtLine = current.line;
  u32 stmtCol = current.col;
  NodePtr expr = parseExpression();
  expect(TOKEN_SEMICOLON, "`;`");

  auto stmt = std::make_unique<ExpressionStatementNode>(std::move(expr));
  stmt->line = stmtLine;
  stmt->col = stmtCol;
  return stmt;
}

NodePtr Parser::parseReturnStmt() {
  Token retTok = expect(TOKEN_RETURN, "`return`");
  NodePtr expr = parseExpression();
  expect(TOKEN_SEMICOLON, "`;`");

  auto node = std::make_unique<ReturnStatementNode>(std::move(expr));
  node->line = retTok.line;
  node->col = retTok.col;
  return node;
}

NodePtr Parser::parseIfStmt() {
  Token ifTok = expect(TOKEN_IF, "`if`");
  expect(TOKEN_LPAREN, "`(`");
  NodePtr cond = parseExpression();
  expect(TOKEN_RPAREN, "`)`");
  NodePtr thenBlock = parseBlock();

  NodePtr elseBlock;
  if (match(TOKEN_ELSE)) {
    elseBlock = parseBlock();
  }

  auto node = std::make_unique<IfNode>(std::move(cond), std::move(thenBlock), std::move(elseBlock));
  node->line = ifTok.line;
  node->col = ifTok.col;
  return node;
}

NodePtr Parser::parseWhileStmt() {
  Token whileTok = expect(TOKEN_WHILE, "`while`");
  expect(TOKEN_LPAREN, "`(`");
  NodePtr cond = parseExpression();
  expect(TOKEN_RPAREN, "`)`");
  NodePtr body = parseBlock();

  auto node = std::make_unique<WhileNode>(std::move(cond), std::move(body));
  node->line = whileTok.line;
  node->col = whileTok.col;
  return node;
}

NodePtr Parser::parseExpression() {
  return parseEquality();
}

NodePtr Parser::parseEquality() {
  NodePtr left = parseComparison();
  while (check(TOKEN_EQ) || check(TOKEN_NEQ)) {
    BinaryOp op = check(TOKEN_EQ) ? BinaryOp::Eq : BinaryOp::Neq;
    Token opTok = consume();
    NodePtr right = parseComparison();
    auto node = std::make_unique<BinaryExpressionNode>(op, std::move(left), std::move(right));
    node->line = opTok.line;
    node->col = opTok.col;
    left = std::move(node);
  }
  return left;
}

NodePtr Parser::parseComparison() {
  NodePtr left = parseTerm();
  while (check(TOKEN_LT) || check(TOKEN_LE) || check(TOKEN_GT) || check(TOKEN_GE)) {
    BinaryOp op;
    switch (current.type) {
      case TOKEN_LT: op = BinaryOp::Lt; break;
      case TOKEN_LE: op = BinaryOp::Le; break;
      case TOKEN_GT: op = BinaryOp::Gt; break;
      case TOKEN_GE: op = BinaryOp::Ge; break;
      default:       op = BinaryOp::Lt; break; /* unreachable */
    }
    Token opTok = consume();
    NodePtr right = parseTerm();
    auto node = std::make_unique<BinaryExpressionNode>(op, std::move(left), std::move(right));
    node->line = opTok.line;
    node->col = opTok.col;
    left = std::move(node);
  }
  return left;
}

NodePtr Parser::parseTerm() {
  NodePtr left = parseFactor();
  while (check(TOKEN_PLUS) || check(TOKEN_MINUS)) {
    BinaryOp op = check(TOKEN_PLUS) ? BinaryOp::Add : BinaryOp::Sub;
    Token opTok = consume();
    NodePtr right = parseFactor();
    auto node = std::make_unique<BinaryExpressionNode>(op, std::move(left), std::move(right));
    node->line = opTok.line;
    node->col = opTok.col;
    left = std::move(node);
  }
  return left;
}

NodePtr Parser::parseFactor() {
  NodePtr left = parseUnary();
  while (check(TOKEN_STAR) || check(TOKEN_SLASH)) {
    BinaryOp op = check(TOKEN_STAR) ? BinaryOp::Mul : BinaryOp::Div;
    Token opTok = consume();
    NodePtr right = parseUnary();
    auto node = std::make_unique<BinaryExpressionNode>(op, std::move(left), std::move(right));
    node->line = opTok.line;
    node->col = opTok.col;
    left = std::move(node);
  }
  return left;
}

NodePtr Parser::parseUnary() {
  if (check(TOKEN_MINUS)) {
    Token opTok = consume();
    NodePtr operand = parseUnary();
    auto node = std::make_unique<UnaryExpressionNode>(UnaryOp::Neg, std::move(operand));
    node->line = opTok.line;
    node->col = opTok.col;
    return node;
  }
  return parsePrimary();
}

NodePtr Parser::parsePrimary() {
  Token tok = current;

  if (check(TOKEN_INTEGER_LITERAL)) {
    consume();
    i64 v = static_cast<i64>(std::strtoll(tok.value.c_str(), nullptr, 10));
    auto node = std::make_unique<IntLiteralNode>(v);
    node->line = tok.line;
    node->col = tok.col;
    return node;
  }

  if (check(TOKEN_FLOAT_LITERAL)) {
    consume();
    f64 v = std::strtod(tok.value.c_str(), nullptr);
    auto node = std::make_unique<FloatLiteralNode>(v);
    node->line = tok.line;
    node->col = tok.col;
    return node;
  }

  if (check(TOKEN_TRUE) || check(TOKEN_FALSE)) {
    bool v = check(TOKEN_TRUE);
    consume();
    auto node = std::make_unique<BoolLiteralNode>(v);
    node->line = tok.line;
    node->col = tok.col;
    return node;
  }

  if (check(TOKEN_LPAREN)) {
    consume();
    NodePtr expr = parseExpression();
    expect(TOKEN_RPAREN, "`)`");
    return expr;
  }

  if (check(TOKEN_IDENTIFIER)) {
    consume();
    if (check(TOKEN_LPAREN)) {
      consume();
      auto call = std::make_unique<FunctionCallNode>(tok.value);
      call->line = tok.line;
      call->col = tok.col;
      if (!check(TOKEN_RPAREN)) {
        while (true) {
          call->arguments.push_back(parseExpression());
          if (!match(TOKEN_COMMA)) {
            break;
          }
        }
      }
      expect(TOKEN_RPAREN, "`)`");
      return call;
    }
    auto var = std::make_unique<VariableNode>(tok.value);
    var->line = tok.line;
    var->col = tok.col;
    return var;
  }

  error(current, "expected expression");
}
