/*******************************************************************************************************************************
 * @file   file_io.cc
 *
 * @brief  File I/O helper implementations.
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <fstream>
#include <sstream>
#include <stdexcept>

/* Inter-component Headers */

/* Intra-component Headers */
#include <utils/file_io.h>

namespace yarn {

std::string readFile(const std::string &path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    throw std::runtime_error("could not open file: " + path);
  }
  std::ostringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

}  // namespace yarn
