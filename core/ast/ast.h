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
#include <string>
#include <vector>
#include <memory>

/* Inter-component Headers */

/* Intra-component Headers */

/**
 * @defgroup YarnCompilerAST
 * @brief    Abstract Syntax Tree for the Yarn Compiler
 * @{
 */

 enum class ASTNodeType {
    Literal,
    Variable,
    BinaryExpression,
    FunctionCall,
    FunctionDeclaration,
    ReturnStatement,
    Block
};

/**
 * @brief   AST Node
 */
class ASTNode {
public:
    virtual ~ASTNode() = default;
    virtual ASTNodeType getType() const = 0;
};

/**
 * @brief   Literal node
 * @example 42, "hello", 3.14
 */
class LiteralNode : public ASTNode {
    public:
};

/**
 * @brief   Variable node
 * @example x, myVar
 */
class VariableNode : public ASTNode {
public:
    std::string name;
    
    VariableNode(std::string name) : name(name) {}
    ASTNodeType getType() const override { return ASTNodeType::Variable; }
};

/**
 * @brief   Binary expression node
 * @example x + y, a * b
 */
class BinaryExpressionNode : public ASTNode {
    public:
};

/**
 * @brief   Function call node
 * @example foo(), bar()
 */
class FunctionCallNode : public ASTNode {
    public:
        std::string functionName;
        std::vector<std::unique_ptr<ASTNode>> arguments;

        FunctionCallNode(std::string name) : functionName(name) {}
        ASTNodeType getType() const override { return ASTNodeType::FunctionCall; }
};

/**
 * @brief   Function parameter
 */
struct Parameter {
    std::string name;
    std::string type;
};

/**
 * @brief   Function declaration node
 * @example func<i32> main(data: f64) { ... }
 */
class FunctionDeclarationNode : public ASTNode {
public:
    std::string name;
    std::vector<Parameter> parameters;
    std::string returnType;
    std::unique_ptr<ASTNode> body;
    
    FunctionDeclarationNode(std::string name) : name(name) {}
    ASTNodeType getType() const override { return ASTNodeType::FunctionDeclaration; }
};

/**
 * @brief   Return statement node
 * @example return x + y;
 */
class ReturnStatementNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> expression;
    
    ReturnStatementNode(std::unique_ptr<ASTNode> expr) : expression(std::move(expr)) {}
    ASTNodeType getType() const override { return ASTNodeType::ReturnStatement; }
};

/**
 * @brief   Block node
 * @example { statement1; statement2; ... }
 */
class BlockNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> statements;
    
    ASTNodeType getType() const override { return ASTNodeType::Block; }
};

/** @} */
