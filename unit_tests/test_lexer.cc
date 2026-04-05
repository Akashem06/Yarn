/*******************************************************************************************************************************
 * @file   test_lexer.cc
 *
 * @brief  Lexer test file
 *
 * @date   2025-05-01
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <iostream>
#include <string>

/* Inter-component Headers */
#include <gtest/gtest.h>

/* Intra-component Headers */
#include <lexer/lexer.h>

class LexerTest : public ::testing::Test {
protected:
    std::string test_string;
    Lexer lexer;

    LexerTest() : test_string(""), lexer(test_string) {}

    void setInput(std::string input) {
        test_string = input;
        lexer = Lexer(test_string);
    }

    Token getNextToken() {
        return lexer.getNextToken();
    }
};

TEST_F(LexerTest, TestStringAndCharLiterals) {
    setInput("string s = \"Hello\"; char c = 'A';");

    Token token = getNextToken(); 
    EXPECT_EQ(token.type, TOKEN_TYPE);
    EXPECT_EQ(token.value, "string");

    token = getNextToken(); 
    EXPECT_EQ(token.type, TOKEN_IDENTIFIER);
    EXPECT_EQ(token.value, "s");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_ASSIGN);
    EXPECT_EQ(token.value, "=");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_STRING_LITERAL);
    EXPECT_EQ(token.value, "Hello");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_SEMICOLON);
    EXPECT_EQ(token.value, ";");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_IDENTIFIER);
    EXPECT_EQ(token.value, "char");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_IDENTIFIER);
    EXPECT_EQ(token.value, "c");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_ASSIGN);
    EXPECT_EQ(token.value, "=");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_CHAR_LITERAL);
    EXPECT_EQ(token.value, "A");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_SEMICOLON);
    EXPECT_EQ(token.value, ";");
}

TEST_F(LexerTest, TestArithmeticOperators) {
    setInput("x = 1 + 2 - 3 * 4 / 5;");

    Token token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_IDENTIFIER);
    EXPECT_EQ(token.value, "x");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_ASSIGN);
    EXPECT_EQ(token.value, "=");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_INTEGER_LITERAL);
    EXPECT_EQ(token.value, "1");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_PLUS);
    EXPECT_EQ(token.value, "+");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_INTEGER_LITERAL);
    EXPECT_EQ(token.value, "2");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_MINUS);
    EXPECT_EQ(token.value, "-");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_INTEGER_LITERAL);
    EXPECT_EQ(token.value, "3");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_STAR);
    EXPECT_EQ(token.value, "*");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_INTEGER_LITERAL);
    EXPECT_EQ(token.value, "4");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_SLASH);
    EXPECT_EQ(token.value, "/");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_INTEGER_LITERAL);
    EXPECT_EQ(token.value, "5");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_SEMICOLON);
    EXPECT_EQ(token.value, ";");
}

TEST_F(LexerTest, TestLexerFunction) {
    setInput("func<i32> main() { i32 x = 10; f64 y = 3.14; return 1.23; }");

    Token token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_FUNC);
    EXPECT_EQ(token.value, "func");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_FUNC_RETURN_TYPE);
    EXPECT_EQ(token.value, "i32");

    /* Check for 'main' identifier */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_IDENTIFIER);
    EXPECT_EQ(token.value, "main");

    /* Check for '(' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_LPAREN);
    EXPECT_EQ(token.value, "(");

    /* Check for ')' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_RPAREN);
    EXPECT_EQ(token.value, ")");

    /* Check for '{' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_LBRACE);
    EXPECT_EQ(token.value, "{");

    /* Check for 'i32' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_TYPE);
    EXPECT_EQ(token.value, "i32");

    /* Check for identifier type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_IDENTIFIER);
    EXPECT_EQ(token.value, "x");

    /* Check for '=' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_ASSIGN);
    EXPECT_EQ(token.value, "=");

    /* Check for integer literal */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_INTEGER_LITERAL);
    EXPECT_EQ(token.value, "10");

    /* Check for ';' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_SEMICOLON);
    EXPECT_EQ(token.value, ";");

    /* Check for 'f64' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_TYPE);
    EXPECT_EQ(token.value, "f64");

    /* Check for identifier type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_IDENTIFIER);
    EXPECT_EQ(token.value, "y");

    /* Check for '=' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_ASSIGN);
    EXPECT_EQ(token.value, "=");

    /* Check for floating-point literal */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_FLOAT_LITERAL);
    EXPECT_EQ(token.value, "3.14");

    /* Check for ';' type */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_SEMICOLON);
    EXPECT_EQ(token.value, ";");

    /* Check for 'return' */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_IDENTIFIER);
    EXPECT_EQ(token.value, "return");

    /* Check for float literal */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_FLOAT_LITERAL);
    EXPECT_EQ(token.value, "1.23");

    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_SEMICOLON);
    EXPECT_EQ(token.value, ";");

    /* Check for closing '}' */
    token = getNextToken();
    EXPECT_EQ(token.type, TOKEN_RBRACE);
    EXPECT_EQ(token.value, "}");
}
