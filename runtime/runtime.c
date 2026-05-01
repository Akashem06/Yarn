/*******************************************************************************************************************************
 * @file   runtime.c
 *
 * @brief  Yarn runtime library — minimal C functions callable from Yarn programs.
 *
 * @date   2025-05-04
 * @author Aryan Kashem
 *******************************************************************************************************************************/

#include <stdio.h>

void print_i32(int x) {
  printf("%d\n", x);
}

void print_f64(double x) {
  printf("%f\n", x);
}

void print_bool(int x) {
  printf("%s\n", x ? "true" : "false");
}
