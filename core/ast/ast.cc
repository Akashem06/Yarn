/*******************************************************************************************************************************
 * @file   ast.cc
 *
 * @brief  AST source file
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */

/* Inter-component Headers */

/* Intra-component Headers */
#include <ast/ast.h>

YarnType yarnTypeFromString(const std::string &name) {
  if (name == "i32") return YarnType::I32;
  if (name == "f64") return YarnType::F64;
  if (name == "bool") return YarnType::Bool;
  return YarnType::Unknown;
}

const char *yarnTypeToString(YarnType type) {
  switch (type) {
    case YarnType::I32:  return "i32";
    case YarnType::F64:  return "f64";
    case YarnType::Bool: return "bool";
    case YarnType::Void: return "void";
    default:             return "unknown";
  }
}
