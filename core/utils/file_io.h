#pragma once

/*******************************************************************************************************************************
 * @file   file_io.h
 *
 * @brief  File I/O helpers for the Yarn compiler driver.
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */
#include <string>

/* Inter-component Headers */

/* Intra-component Headers */

namespace yarn {

/**
 * @brief   Read the entire contents of a file into a string.
 * @throws  std::runtime_error if the file cannot be opened.
 */
std::string readFile(const std::string &path);

}  // namespace yarn
